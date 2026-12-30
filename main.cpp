#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#pragma comment(lib,"comctl32.lib")
#include <mmsystem.h>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <tinyasr.h>
#include "hindi.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <fstream>
#include <memory>
#include <thread>
#include <vector>
#include <mutex>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

using namespace std;
using winrt::Windows::Data::Json::JsonArray;

constexpr UINT done = WM_APP + 1;
constexpr UINT level = WM_APP + 2;
constexpr UINT failed = WM_APP + 3;
constexpr UINT listening = WM_APP + 4;
constexpr int recordId = 101, languageId = 103;
#include "languages.h"
HWND panel, editor, recordButton, languageBox, indicator;
HWND lastField;
HFONT bodyFont, bold;
HBRUSH panelBrush, fieldBrush;
wstring statusText, result;
thread worker;
atomic_bool stopRequested;
bool busy, finishing, shortcut;
ULONGLONG releaseStarted;
int peak;
constexpr UINT preview = WM_APP + 5;
constexpr UINT finishDelivery = WM_APP + 80;
mutex transcriptLock;
vector<wstring> liveWords;
size_t confirmedWords, inserted;
bool paused, inPanel;
using Words = vector<wstring>;
#include "preferences.h"
#include "updates.h"

wstring joinWords(const Words& words, size_t begin, size_t end) {
    wstring text;
    for (size_t i = begin; i < end; ++i) {
        if (i && !iswspace(words[i][0])) text += L' ';
        text += words[i];
    }
    return text;
}


// A new recognition session still starts for every recording. Reuse the
// weights until the language pack changes or five idle minutes pass.
unique_ptr<tinyasr_models,decltype(&tinyasr_free)> cached{nullptr,tinyasr_free};
string cachedFile;
tinyasr_models* modelFor(const Language& lang) {
    if (!cached || cachedFile!=lang.file) {
        cached.reset();
        cachedFile=lang.file;
        cached.reset(tinyasr_load_file(lang.file,"vad.bin",nullptr,0));
    }
    return cached.get();
}

struct Decoder {
    tinyasr_models* model;
    unique_ptr<tinyasr_session, decltype(&tinyasr_session_free)> session;
    Words committed;
    const vector<Entry> rules;
    bool trace, roman;
    bool sentenceStart = true;

    explicit Decoder(const Language& lang, bool testing = false, vector<Entry> entries = dictionary)
        : model(modelFor(lang)),
          session(model ? tinyasr_session_new(model, lang.code, nullptr, 0, 0, nullptr, 0) : nullptr,
                  tinyasr_session_free), rules(move(entries)), trace(testing), roman(lang.roman) {
        if (!session) throw L"Could not load the selected language. Check the model files.";
        string hints;
        for (auto const& entry:rules) {
            hints += winrt::to_string(entry.spelling);
            hints += '\n';
        }
        if (!hints.empty()) tinyasr_session_set_context(session.get(),hints.c_str(),nullptr,nullptr,0);
    }

    void append(Words& words, const JsonArray& array) {
        for (auto const& item : array) {
            auto word = item.GetObject().GetNamedString(L"text");
            if (word.empty()) continue;
            wstring text = roman ? hindi::romanize(word.c_str(), sentenceStart) : wstring(word.c_str());
            if (!text.empty()) words.push_back(move(text));
        }
    }

    void update(const char* json, bool final = false) {
        if (!json) throw L"Recognition interrupted.";
        size_t before = committed.size();
        for (auto const& item : JsonArray::Parse(winrt::to_hstring(json))) {
            auto event = item.GetObject();
            auto type=event.GetNamedString(L"type");
            if (type == L"commit") {
                Words phrase;
                append(phrase,event.GetNamedArray(L"words"));
                if (!phrase.empty()) {
                    auto text = joinWords(phrase,0,phrase.size());
                    committed.push_back(correctPhrase(text,rules));
                }
            }
        }
        // Partial hypotheses can change word count and order. Only the engine's
        // full-context commits form an append-only sequence across pauses.
        if (!final && before == committed.size()) return;
        if (trace) {
            if (!final) fprintf(stderr, "Committed %zu phrases\n", committed.size());
            return;
        }
        lock_guard guard(transcriptLock);

        liveWords.insert(liveWords.end(),committed.begin()+liveWords.size(),committed.end());
        confirmedWords = committed.size();
        if (!final) PostMessage(panel, preview, 0, 0);
    }
    void push(const short* samples, size_t count) {
        float pcm[1600];
        for (size_t i = 0; i < count; ++i) pcm[i] = samples[i] / 32768.f;
        update(tinyasr_session_push(session.get(), pcm, count));
    }

    wstring finish() {
        update(tinyasr_session_finish(session.get()), true);
        return joinWords(committed, 0, committed.size());
    }
};

struct Microphone {
    HANDLE ready = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    HWAVEIN device{};
    WAVEHDR buffers[10]{};
    short samples[10][1600]{};

    void open() {
        WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, 16000, 32000, 2, 16, 0};
        if (!ready || waveInOpen(&device, WAVE_MAPPER, &format, DWORD_PTR(ready), 0, CALLBACK_EVENT))
            throw L"Check your default microphone and Windows mic access.";
        for (int i = 0; i < 10; ++i) {
            auto& buffer = buffers[i];
            buffer.lpData = reinterpret_cast<char*>(samples[i]);
            buffer.dwBufferLength = sizeof samples[i];
            if (waveInPrepareHeader(device, &buffer, sizeof buffer) ||
                waveInAddBuffer(device, &buffer, sizeof buffer))
                throw L"Could not prepare the microphone.";
        }
        if (waveInStart(device)) throw L"Could not start the microphone.";
    }

    ~Microphone() {
        if (device) {
            waveInReset(device);
            for (auto& buffer : buffers)
                if (buffer.dwFlags & WHDR_PREPARED)
                    waveInUnprepareHeader(device, &buffer, sizeof buffer);
            waveInClose(device);
        }
        if (ready) CloseHandle(ready);
    }
};

wstring dictate(const Language& lang, vector<Entry> entries) {
    winrt::init_apartment();
    Microphone mic;
    mic.open();
    PostMessage(panel, listening, 0, 0);
    Decoder decoder(lang,false,move(entries));
    int index = 0;
    while (true) {
        bool ending = stopRequested.load();
        if (ending) waveInReset(mic.device);
        else WaitForSingleObject(mic.ready, 100);
        for (int n = 0; n < 10; ++n) {
            auto& buffer = mic.buffers[index];
            if (!(buffer.dwFlags & WHDR_DONE)) break;
            size_t count = buffer.dwBytesRecorded / sizeof(short);
            if (count) {
                int amplitude = 0;
                for (size_t i = 0; i < count; ++i)
                    amplitude = max(amplitude, abs(int(mic.samples[index][i])));
                PostMessage(panel, level, amplitude, 0);
                decoder.push(mic.samples[index], count);
            }
            if (!ending && waveInAddBuffer(mic.device, &buffer, sizeof buffer))
                throw L"Microphone disconnected. Check your audio input.";
            index = (index + 1) % 10;
        }
        if (ending) return decoder.finish();
    }
}

// Test the same decoder with a 16 kHz mono signed 16-bit PCM WAV.
int testAudio(const wchar_t* path, const Language& lang) {
    winrt::init_apartment();
    ifstream input(path, ios::binary);
    input.seekg(12);
    DWORD tag, size;
    while (input.read(reinterpret_cast<char*>(&tag), 4) &&
           input.read(reinterpret_cast<char*>(&size), 4)) {
        if (tag == 0x61746164) {
            Decoder decoder(lang, true);
            short samples[1600];
            while (size) {
                auto bytes = min<DWORD>(size, sizeof samples);
                if (!input.read(reinterpret_cast<char*>(samples), bytes)) return 2;
                decoder.push(samples, bytes / 2);
                size -= bytes;
            }
            auto text = winrt::to_string(decoder.finish());
            printf("%s\n", text.c_str());
            return text.empty() ? 1 : 0;
        }
        input.seekg(size + (size % 2), ios::cur);
    }
    return 2;
}

void status(wstring message) {
    statusText = move(message);
    InvalidateRect(panel, nullptr, FALSE);
}

bool hasModifier() {
    for (int key : {VK_CONTROL, VK_MENU, VK_SHIFT, VK_LWIN, VK_RWIN})
        if (GetAsyncKeyState(key) & 0x8000) return true;
    return false;
}

bool typeText(HWND field, const wstring& text) {
    GUITHREADINFO current{sizeof(GUITHREADINFO)};
    if (hasModifier() || !GetGUIThreadInfo(0, &current) ||
        current.hwndFocus != field || current.hwndActive != GetForegroundWindow()) return false;
    // Insert the phrase as a single edit in native Windows text boxes.
    // Other controls (including browsers) receive one Unicode input batch.
    wchar_t cls[64]{};
    GetClassName(field, cls, 64);
    if (!_wcsicmp(cls, L"Edit") || !_wcsnicmp(cls, L"RichEdit", 8)) {
        if (GetWindowLongPtr(field, GWL_STYLE) & ES_READONLY) return false;
        DWORD_PTR response{};
        return SendMessageTimeout(field, EM_REPLACESEL, TRUE, LPARAM(text.c_str()),
            SMTO_ABORTIFHUNG | SMTO_BLOCK, 500, &response) != 0;
    }
    vector<INPUT> keys;
    for (wchar_t ch : text) {
        INPUT key{};
        key.type = INPUT_KEYBOARD;
        key.ki.wScan = ch;
        key.ki.dwFlags = KEYEVENTF_UNICODE;
        keys.push_back(key);
        key.ki.dwFlags |= KEYEVENTF_KEYUP;
        keys.push_back(key);
    }
    return SendInput(UINT(keys.size()), keys.data(), sizeof(INPUT)) == keys.size();
}

#include "history.h"

void publishText() {
    Words words;
    size_t count;
    {
        lock_guard guard(transcriptLock);
        count = confirmedWords;
        if(count<=inserted) return;
        words.assign(liveWords.begin()+inserted,liveWords.begin()+count);
    }
    if (paused || hasModifier() || count <= inserted) return;
    // Resolve the keyboard focus for every group of words, even across apps.
    GUITHREADINFO focus{sizeof(GUITHREADINFO)};
    if (!GetGUIThreadInfo(0, &focus) || !focus.hwndFocus ||
        focus.hwndActive == panel || IsChild(panel, focus.hwndFocus) ||
        (focus.flags & (GUI_INMENUMODE | GUI_INMOVESIZE | GUI_POPUPMENUMODE))) return;
    auto chunk = joinWords(words,0,words.size());
    if(inserted && !chunk.empty() && !iswspace(chunk.front())) chunk.insert(0,1,L' ');
    if (lastField != focus.hwndFocus && !chunk.empty() && chunk.front() == L' ')
        chunk.erase(0, 1);
    inPanel=false;

    if (typeText(focus.hwndFocus, chunk)) {
        inserted = count;
        lastField = focus.hwndFocus;
    } else {
        paused = true;
        status(L"Typing paused. Review your text here.");
    }
}
#include "notch.h"
#include "design.h"
void toggle(bool fromButton=false);
#include "controls.h"

void toggle(bool fromButton) {
    if (finishing || captureKey) return;
    if (busy) {
        finishing = true;
        stopRequested = true;
        hideNotch();
        history::layout();
        SetWindowText(recordButton, L"Finishing...");
        InvalidateRect(recordButton,nullptr,FALSE);
        status(L"Finishing transcription...");
        return;
    }
    int lang = int(SendMessage(languageBox, CB_GETCURSEL, 0, 0));
    if (lang < 0 || lang >= int(size(languages))) {
        status(L"Choose a language to start.");
        return;
    }
    if (page==3 && !history::leaveEditor()) return;
    if (GetForegroundWindow()==panel && !fromButton && !IsIconic(panel)) ShowWindow(panel,SW_MINIMIZE);

    inPanel=fromButton;


    KillTimer(panel,77);
    showReview(false);
    HWND active = GetForegroundWindow();
    lastField = nullptr;
    inserted = confirmedWords = 0;
    liveWords.clear();
    history::recording.clear();
    paused = false;
    result.clear();
    peak = 0;
    showNotch(active);
    busy = true;
    stopRequested = false;

    EnableWindow(keyButton,FALSE);
    EnableWindow(languageBox, FALSE);
    EnableWindow(history::erase,FALSE);
    InvalidateRect(GetDlgItem(panel,learnId),nullptr,FALSE);
    SetWindowText(recordButton, L"Stop dictation");
    InvalidateRect(recordButton,nullptr,TRUE);
    status(L"Opening microphone...");
    worker = thread([lang,entries=dictionary]() mutable {
        try {
            result = dictate(languages[lang],move(entries));
            PostMessage(panel, done, 0, 0);
        } catch (const wchar_t* error) {
            PostMessage(panel, failed, 0, LPARAM(error));
        } catch (...) {
            PostMessage(panel, failed, 0, LPARAM(L"Recognition failed. Please retry."));
        }
    });
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: paint(hwnd); return 0;
    case WM_PRINTCLIENT: {
        RECT area;
        GetClientRect(hwnd,&area);
        drawPanel(HDC(wp),area);
        return 0;
    }
    case WM_DRAWITEM:
        renderControl(*reinterpret_cast<DRAWITEMSTRUCT*>(lp));
        return TRUE;
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
        SetBkColor(HDC(wp), RGB(26,35,43));
        SetTextColor(HDC(wp), ink);
        return LRESULT(fieldBrush);
    case updateResult:
        if (autoUpdate) {
            notice=wp==1?L"Update ready. Reopen JustMoan.":wp==2?L"Update unavailable. Will retry later.":L"You're up to date.";
            InvalidateRect(panel,nullptr,FALSE);
        }
        return 0;
    case WM_TIMER:
        if(wp==81) { checkUpdates(); return 0; }
        if(wp==79) {history::findBatch();return 0;}
        if (wp==78 && busy && !worker.joinable()) {
            if (hasModifier() && GetTickCount64()-releaseStarted<1500) return 0;
            KillTimer(panel,78);
            SendMessage(panel,finishDelivery,0,0);
            return 0;
        }
        if (wp==77 && !busy) {
            KillTimer(panel,77);
            cached.reset();
        }
        return 0;
    case WM_COMMAND:
        command(LOWORD(wp),HIWORD(wp));
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp)==WA_INACTIVE && captureKey) {
            captureKey=false;
            notice.clear();
            refreshShortcut();
        }
        break;
    case WM_HOTKEY:
        if (int(wp)==hotId && !captureKey) toggle();
        return 0;
    case stopFromNotch:
        if (busy && !finishing) toggle();
        return 0;
    case preview:
        if (busy) {publishText(); history::storeConfirmed();}
        return 0;
    case listening:
        if (!finishing) {
            micReady = true;
            drawNotch();
            status(L"Listening. Click Stop or use your shortcut.");
        }
        return 0;
    case level:
        peak = int(wp);

        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case done:
    case failed: {
        worker.join();
        SetTimer(panel,77,300000,nullptr);
        if (msg==failed && result.empty()) result=joinWords(liveWords,0,liveWords.size());
        hideNotch();
        // A short utterance may finish before the shortcut keys are released.
        if (msg==done && hasModifier() && inserted<confirmedWords && !inPanel) {
            releaseStarted=GetTickCount64();
            SetTimer(panel,78,16,nullptr);
            return 0;
        }
        [[fallthrough]];
    }
    case finishDelivery: {
        busy = finishing = false;
        EnableWindow(keyButton,TRUE);
        EnableWindow(languageBox, TRUE);
        SendMessage(editor, EM_SETREADONLY, FALSE, 0);
        SetWindowText(recordButton, L"Start dictation");
        if(msg!=failed && !result.empty()) publishText();

        history::layout();
        bool saved=history::storeConfirmed(true);
        if (msg == failed) {
            if(!result.empty()) showReview(true);
            status(reinterpret_cast<const wchar_t*>(lp));
        }
        else if (result.empty()) {
            status(L"No speech detected. Try again.");
            ShowWindow(hwnd, SW_RESTORE);
        }
        else {

            
            if (inPanel) {
                showReview(true);
                status(L"Dictation saved");
                if (IsIconic(hwnd)) ShowWindow(hwnd,SW_RESTORE);
            } else if (!paused && inserted == confirmedWords) {
                status(L"Ready to dictate");

            }
            else {
                showReview(true);
                status(L"Review your dictation below.");
                ShowWindow(hwnd, SW_RESTORE);
            }
        }
        if (msg == failed) ShowWindow(hwnd, SW_RESTORE);

        if (!saved) {
            showReview(true);
            notice=L"Could not save. Edit and retry.";
            ShowWindow(hwnd,SW_RESTORE);
        }
        EnableWindow(history::erase,!history::current.empty());
        InvalidateRect(panel,nullptr,FALSE);
        InvalidateRect(recordButton,nullptr,FALSE);
        return 0;
    }
    case WM_QUERYENDSESSION:
        if (page==3) history::saveEdits();
        return TRUE;
    case WM_CLOSE:
        if (busy && !worker.joinable()) {
            KillTimer(panel,78);
            history::storeConfirmed(true);
        }
        if (!history::leaveEditor()) return 0;
        if (shortcut) UnregisterHotKey(panel,hotId);
        stopRequested = true;
        if (worker.joinable()) {
            worker.join();
            history::storeConfirmed(true);
        }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int show) {
    wchar_t path[32768];
    GetModuleFileName(nullptr, path, 32768);
    *wcsrchr(path, L'\\') = 0;
    SetCurrentDirectory(path);
    if (wstring_view(args)==L"--history") show=SW_SHOWNORMAL;
    bool testHindi = wstring(args).starts_with(L"--test-hi ");
    bool testRoman = wstring(args).starts_with(L"--test-hinglish ");
    if (testHindi || testRoman || wstring(args).starts_with(L"--test ")) {
        wstring input = args + (testRoman ? 16 : testHindi ? 10 : 7);
        if (input.size() >= 2 && input.front() == '"' && input.back() == '"')
            input = input.substr(1, input.size()-2);
        try { return testAudio(input.c_str(), languageFor(testRoman ? "hi" : testHindi ? "hi-Deva" : "en")); }
        catch (...) { return 3; }
    }
    auto mutex = CreateMutex(nullptr, FALSE, L"Local\\JustMoanDesktop");
    if (mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing=FindWindow(L"JustMoanDesktop",nullptr);
        if (wstring_view(args)!=L"--startup" && existing) {
            ShowWindow(existing,SW_RESTORE);
            SetForegroundWindow(existing);
            if (wstring_view(args)==L"--history") PostMessage(existing,WM_COMMAND,firstTab+3,0);
        }
        return 0;
    }
    WNDCLASS wc{};
    wc.hInstance = instance;
    wc.lpfnWndProc = windowProc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(instance, MAKEINTRESOURCE(1));
    wc.lpszClassName = L"JustMoanDesktop";
    RegisterClass(&wc);
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT size{0,0,panelWidth,panelHeight};
    AdjustWindowRect(&size, style, FALSE);
    panel = CreateWindow(wc.lpszClassName, L"JustMoan", style, CW_USEDEFAULT, CW_USEDEFAULT,
        size.right-size.left, size.bottom-size.top, nullptr, nullptr, instance, nullptr);
    if (!panel) return 1;
    auto font = [](int height, int weight) {
        return CreateFont(-height,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    };
    heading = font(25,650);
    smallFont = font(14,500);
    bodyFont = font(16,400);
    bold = font(17,600);
    panelBrush = CreateSolidBrush(canvas);
    fieldBrush = CreateSolidBrush(RGB(26,35,43));
    BOOL dark = TRUE;
    COLORREF captionColor = canvas;
    DwmSetWindowAttribute(panel,20,&dark,sizeof dark);
    DwmSetWindowAttribute(panel,35,&captionColor,sizeof captionColor);
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR gdip{};
    if (Gdiplus::GdiplusStartup(&gdip, &startup, nullptr) != Gdiplus::Ok) return 1;
    indicator = createNotch(instance);
    if (!indicator) return 1;
    auto control = [&](LPCWSTR cls, LPCWSTR text, int id, DWORD flags, int x, int y, int w, int h) {
        HWND child = CreateWindow(cls, text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | flags,
            x,y,w,h,panel,HMENU(INT_PTR(id)),instance,nullptr);
        SendMessage(child, WM_SETFONT, WPARAM(bodyFont), FALSE);
        return child;
    };
    auto button=[&](LPCWSTR title,int id,int x,int y,int width,int height){
        return control(L"BUTTON",title,id,BS_OWNERDRAW,x,y,width,height);
    };
    tabs[0]=button(L"Dictation",firstTab,294,14,50,44);
    tabs[3]=button(L"Learn",firstTab+3,350,14,50,44);
    tabs[2]=button(L"Settings",firstTab+2,406,14,50,44);
    INITCOMMONCONTROLSEX common{sizeof(common),ICC_WIN95_CLASSES};
    InitCommonControlsEx(&common);
    HWND tips=CreateWindowEx(WS_EX_TOPMOST,TOOLTIPS_CLASS,nullptr,WS_POPUP|TTS_ALWAYSTIP,
        CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,panel,nullptr,instance,nullptr);
    for(auto h:tabs) if(h) {
        TOOLINFO ti{sizeof(ti)};
        ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
        ti.hwnd=panel;
        ti.uId=UINT_PTR(h);
        ti.lpszText=const_cast<wchar_t*>(h==tabs[0]?L"Dictation":h==tabs[3]?L"Learn":L"Settings");
        SendMessage(tips,TTM_ADDTOOL,0,LPARAM(&ti));
    }
    recordButton = control(L"BUTTON", L"Start dictation", recordId, BS_OWNERDRAW,142,102,200,200);
    languageBox = control(L"COMBOBOX", L"", languageId, CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL,93,389,363,418);
    originalLanguageProc = WNDPROC(SetWindowLongPtr(languageBox,GWLP_WNDPROC,LONG_PTR(languageProc)));
    SendMessage(languageBox,CB_SETITEMHEIGHT,-1,30);
    SendMessage(languageBox,CB_SETITEMHEIGHT,0,32);
    SendMessage(languageBox, CB_SETMINVISIBLE, 12, 0);
    string initial=winrt::to_string(readSetting(L"Language"));
    if (wstring_view(args)==L"--hinglish") initial="hi";
    if (wstring_view(args)==L"--hindi") initial="hi-Deva";
    initial=languageFor(initial.empty() ? "en" : initial).code;
    for (auto const& language : languages) {
        auto row = SendMessage(languageBox, CB_ADDSTRING, 0, LPARAM(language.name));
        if (row < 0) return 1;
        if (initial == string_view(language.code))
            SendMessage(languageBox, CB_SETCURSEL, row, 0);
    }
    SendMessage(languageBox, CB_SETTOPINDEX, 0, 0);
    editor = control(L"EDIT", L"", 104, ES_MULTILINE | ES_AUTOVSCROLL | ES_NOHIDESEL | ES_WANTRETURN,40,339,404,78);
    SetWindowText(editor,L"");
    SendMessage(editor,EM_SETLIMITTEXT,1000000,0);

    button(L"Approve & next",learnId,28,463,252,46);
    history::erase=button(L"Delete recording",history::eraseId,290,463,166,46);
    history::list=control(L"LISTBOX",L"",history::listId,WS_CLIPSIBLINGS|LBS_NOTIFY|LBS_OWNERDRAWFIXED|LBS_NODATA|LBS_NOINTEGRALHEIGHT|WS_VSCROLL,28,127,428,380);
    SendMessage(history::list,LB_SETITEMHEIGHT,0,76);
    history::search=control(L"EDIT",L"",history::searchId,ES_AUTOHSCROLL,42,87,342,23);
    SendMessage(history::search,EM_SETLIMITTEXT,120,0);
    history::findButton=button(L"Search",history::findId,404,79,52,38);
    SetWindowSubclass(history::list,history::listProc,1,0);
    history::stop=button(L"Stop",history::stopId,310,79,146,40);
    auto tip=[&](HWND h,const wchar_t* text) {
        TOOLINFO ti{sizeof(ti)};
        ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
        ti.hwnd=panel;
        ti.uId=UINT_PTR(h);
        ti.lpszText=const_cast<wchar_t*>(text);
        SendMessage(tips,TTM_ADDTOOL,0,LPARAM(&ti));
    };
    tip(history::findButton,L"Search recordings");
    tip(history::erase,L"Delete recording");
    tip(GetDlgItem(panel,learnId),L"Save and learn");
    history::initialize();
    history::load(0);
    keyButton=button(L"Change shortcut",keyId,216,456,240,44);
    startupButton=button(L"On",startupId,346,127,98,42);
    modeToggle=button(L"Hide recording indicator",modeId,346,245,98,42);
    tip(keyButton,L"Change shortcut");
    updateButton=button(L"Automatic updates",updateId,346,363,98,42);
    autoUpdate=readSetting(L"AutoUpdate")==L"1";
    initPreferences(args);
    SetTimer(panel,81,86400000,nullptr);
    checkUpdates();
    history::populate();
    if (wstring_view(args)==L"--history") switchPage(3);
    ShowWindow(panel, wstring_view(args)==L"--startup" ? SW_SHOWMINNOACTIVE : show);
    MSG msg;
    while (GetMessage(&msg,nullptr,0,0)>0) {
        if (captureBinding(msg)) continue;
        if(page==3 && msg.message==WM_MOUSEWHEEL) {
            HWND target=WindowFromPoint(msg.pt);
            if(target==panel || IsChild(panel,target)) {
                SendMessage(target==editor && SendMessage(editor,EM_GETLINECOUNT,0,0)>2?target:history::list,WM_MOUSEWHEEL,msg.wParam,msg.lParam);
                continue;
            }
        }
        if(msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN && msg.hwnd==history::search) {
            command(history::findId,BN_CLICKED);
            continue;
        }
        if (msg.message==WM_KEYDOWN && msg.wParam==VK_ESCAPE && page==3) {
            switchPage(0);
            continue;
        }
        if (msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN && msg.hwnd==editor && GetKeyState(VK_SHIFT)>=0) {
            command(learnId,BN_CLICKED);
            continue;
        }
        if (!IsDialogMessage(panel,&msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    DestroyWindow(indicator);
    DeleteObject(panelBrush);
    DeleteObject(fieldBrush);
    DeleteObject(heading);
    DeleteObject(smallFont);
    DeleteObject(bodyFont);
    DeleteObject(bold);
    Gdiplus::GdiplusShutdown(gdip);
    return 0;
}

