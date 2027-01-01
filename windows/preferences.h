#pragma once
#include <string_view>

constexpr wchar_t settingsKey[] = L"Software\\JustMoan";
constexpr wchar_t runKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr int firstTab=110, keyId=130, startupId=131, learnId=133;
HWND tabs[4], keyButton, startupButton;
HFONT heading, smallFont;
int page, hotId=1;
bool captureKey, autostart, settingsAvailable=true;
UINT modifiers=MOD_CONTROL | MOD_ALT, letter='O';
wstring notice;

wstring readSetting(const wchar_t* name, const wchar_t* key=settingsKey) {
    DWORD bytes=0;
    if (RegGetValue(HKEY_CURRENT_USER,key,name,RRF_RT_REG_SZ,nullptr,nullptr,&bytes)!=ERROR_SUCCESS) return {};
    vector<wchar_t> value(bytes/sizeof(wchar_t)+1);
    if (RegGetValue(HKEY_CURRENT_USER,key,name,RRF_RT_REG_SZ,nullptr,value.data(),&bytes)!=ERROR_SUCCESS) return {};
    return value.data();
}

bool saveSetting(const wchar_t* name, const wstring& value, const wchar_t* key=settingsKey) {
    return RegSetKeyValue(HKEY_CURRENT_USER,key,name,REG_SZ,value.c_str(),
        DWORD((value.size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS;
}

bool setStartup(bool on) {
    if (!on) {
        auto error=RegDeleteKeyValue(HKEY_CURRENT_USER,runKey,L"JustMoan");
        return error==ERROR_SUCCESS || error==ERROR_FILE_NOT_FOUND;
    }
    wchar_t path[32768]{};
    GetModuleFileName(nullptr,path,32768);
    wstring command=L"\""+wstring(path)+L"\" --startup";
    if (command.size()>259) return false;
    return saveSetting(L"JustMoan",command,runKey);
}

struct Entry {
    wstring heard, spelling;
    wstring_view pattern() const { return heard.empty() ? spelling : heard; }
};
vector<Entry> dictionary;

wstring trimmed(wstring text) {
    auto begin=text.find_first_not_of(L" \t\n\r");
    if (begin==wstring::npos) return {};
    return text.substr(begin,text.find_last_not_of(L" \t\n\r")-begin+1);
}
bool sameText(wstring_view a, wstring_view b) {
    return a.size()==b.size() && CompareStringOrdinal(a.data(),int(a.size()),b.data(),int(b.size()),TRUE)==CSTR_EQUAL;
}
bool wordChar(wchar_t ch) {
    WORD type{};
    GetStringTypeW(CT_CTYPE1,&ch,1,&type);
    return (type & (C1_ALPHA | C1_DIGIT)) || ch==L'_';
}

// Compare complete phrases. Never feed a replacement back into another rule.
wstring correctPhrase(wstring_view source, const vector<Entry>& entries) {
    if (entries.empty()) return wstring(source);
    wstring output;
    for (size_t i=0;i<source.size();) {
        const Entry* match=nullptr;
        size_t longest=0;
        if (!i || !wordChar(source[i-1])) {
            for (auto const& entry : entries) {
                auto consider=[&](wstring_view pattern) {
                    size_t end=i+pattern.size();
                    if (pattern.size()<=longest || end>source.size()) return;
                    if (sameText(source.substr(i,pattern.size()),pattern) &&
                        (end==source.size() || !wordChar(source[end]))) {
                        longest=pattern.size();
                        match=&entry;
                    }
                };
                consider(entry.pattern());
                if (!entry.heard.empty()) consider(entry.spelling);
            }
        }
        if (match) {
            output+=match->spelling;
            i+=longest;
        } else output+=source[i++];
    }
    return output;
}

void loadDictionary() {
    auto text=readSetting(L"Dictionary");
    for (size_t start=0; start<text.size();) {
        auto end=text.find(L'\n',start);
        auto row=text.substr(start,end-start);
        auto tab=row.find(L'\t');
        if (tab!=wstring::npos && tab+1<row.size())
            dictionary.push_back({row.substr(0,tab),row.substr(tab+1)});
        if (end==wstring::npos) break;
        start=end+1;
    }
}

bool storeDictionary(vector<Entry> updated) {
    wstring data;
    for (const auto& entry:updated) data+=entry.heard+L"\t"+entry.spelling+L"\n";
    if (!saveSetting(L"Dictionary",data)) return false;
    dictionary=move(updated);
    return true;
}

wstring shortcutText() {
    wstring name;
    if (modifiers & MOD_CONTROL) name+=L"Ctrl + ";
    if (modifiers & MOD_ALT) name+=L"Alt + ";
    if (modifiers & MOD_SHIFT) name+=L"Shift + ";
    if (letter>=VK_F1 && letter<=VK_F24) name+=L"F"+to_wstring(letter-VK_F1+1);
    else if (letter==VK_SPACE) name+=L"Space";
    else name+=wchar_t(letter);
    return name;
}

void refreshShortcut() {
    auto title=captureKey ? L"Press a shortcut…" : shortcutText();
    SetWindowText(keyButton,title.c_str());
    InvalidateRect(keyButton,nullptr,FALSE);
    InvalidateRect(panel,nullptr,FALSE);
}

bool bindShortcut(UINT mods, UINT key) {
    if (shortcut && mods==modifiers && key==letter) return true;
    int next=hotId==1 ? 2 : 1;
    if (!RegisterHotKey(panel,next,mods|MOD_NOREPEAT,key)) {
        notice=L"That shortcut is in use. Try another.";
        return false;
    }
    if (!saveSetting(L"Shortcut",to_wstring(MAKELONG(key,mods)))) {
        UnregisterHotKey(panel,next);
        notice=L"Windows could not save your shortcut.";
        return false;
    }
    if (shortcut) UnregisterHotKey(panel,hotId);
    hotId=next;
    modifiers=mods;
    letter=key;
    shortcut=true;
    return true;
}

bool captureBinding(const MSG& msg) {
    if (!captureKey || (msg.message!=WM_KEYDOWN && msg.message!=WM_SYSKEYDOWN)) return false;
    UINT key=UINT(msg.wParam);
    if (key==VK_CONTROL || key==VK_MENU || key==VK_SHIFT) return true;
    if (key==VK_F4 && GetKeyState(VK_MENU)<0) return false;
    if (key==VK_ESCAPE || key==VK_TAB) {
        captureKey=false;
        notice.clear();
        refreshShortcut();
        return key==VK_ESCAPE;
    }
    UINT mods=(GetKeyState(VK_CONTROL)<0 ? MOD_CONTROL : 0) |
              (GetKeyState(VK_MENU)<0 ? MOD_ALT : 0) |
              (GetKeyState(VK_SHIFT)<0 ? MOD_SHIFT : 0);
    bool function=key>=VK_F1 && key<=VK_F24;
    bool normal=(key>='A' && key<='Z') || (key>='0' && key<='9') || key==VK_SPACE;
    if (!function && (!normal || !(mods&(MOD_CONTROL|MOD_ALT)))) {
        notice=L"Use Ctrl or Alt with a letter, number or Space, or an F-key.";
    } else if (bindShortcut(mods,key)) {
        captureKey=false;
        notice=L"Shortcut saved.";
    }
    refreshShortcut();
    return true;
}

