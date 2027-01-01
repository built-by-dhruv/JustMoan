#pragma once
#include <filesystem>
#include <unordered_map>
#include <wincrypt.h>
#pragma comment(lib,"crypt32.lib")

namespace history {
namespace fs=std::filesystem;
constexpr int listId=150, eraseId=151;
HWND list,erase,search,findButton,stop;
constexpr int searchId=152,findId=153,stopId=155;
int cursor=0,remaining=0;
wstring query;
void cancelFind() {
    KillTimer(panel,79);
    remaining=0;
}
wstring recording;
bool editingRow=false;
int pendingLine=-1;
void layout() {
    cancelFind();

    for(auto h:{search,findButton}) ShowWindow(h,page==3 && !busy?SW_SHOWNA:SW_HIDE);
    ShowWindow(stop,page==3 && busy?SW_SHOWNA:SW_HIDE);
    SetWindowText(stop,finishing?L"Saving…":L"Stop");
    EnableWindow(stop,!finishing);

    InvalidateRect(panel,nullptr,FALSE);
}
vector<wstring> ids;
wstring current, original;
int selected=-1, line=0;
vector<wstring> lines;
std::unordered_map<wstring,wstring> previews;
fs::path directory;

void initialize() {
    wchar_t local[MAX_PATH]{};
    auto length=GetEnvironmentVariable(L"LOCALAPPDATA",local,MAX_PATH);
    if (!length || length>=MAX_PATH) return;
    directory=fs::path(local)/L"JustMoan"/L"Dictations";
    error_code ec;
    fs::create_directories(directory,ec);
    for (const auto& file:fs::directory_iterator(directory,ec))
        if (file.path().extension()==L".jm") ids.push_back(file.path().stem().wstring());
    sort(ids.rbegin(),ids.rend());

}

bool write(const wstring& id,const wstring& text) {
    if (directory.empty() || id.empty()) return false;
    DATA_BLOB input{DWORD(text.size()*sizeof(wchar_t)),(BYTE*)text.data()}, encrypted{};
    if (!CryptProtectData(&input,L"JustMoan",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&encrypted)) return false;
    auto tmp=directory/(id+L".tmp");
    ofstream file(tmp,ios::binary|ios::trunc);
    file.write((char*)encrypted.pbData,encrypted.cbData);
    LocalFree(encrypted.pbData);
    file.close();
    return file && MoveFileEx(tmp.c_str(),(directory/(id+L".jm")).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}

wstring read(const wstring& id) {
    ifstream stream(directory/(id+L".jm"),ios::binary|ios::ate);
    auto n=stream.tellg();
    if (n<=0 || n>8000000) return {};
    vector<BYTE> data(static_cast<size_t>(n));
    stream.seekg(0);
    if (!stream.read((char*)data.data(),n)) return {};
    DATA_BLOB input{DWORD(data.size()),data.data()}, plain{};
    if (!CryptUnprotectData(&input,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&plain)) return {};
    wstring value((wchar_t*)plain.pbData,plain.cbData/sizeof(wchar_t));
    LocalFree(plain.pbData);
    return value;
}

wstring timestamp() {
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t value[64];
    swprintf_s(value,L"%04d-%02d-%02d  %02d-%02d-%02d-%03d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
    return value;
}

wstring previewFor(int row) {
    if (selected>=0 && row>=selected && row<selected+int(lines.size()))
        return lines[row-selected];
    if (row>selected && selected>=0) row-=int(lines.size())-1;
    if(row<0 || row>=int(ids.size())) return {};
    auto& id=ids[row];
    if(auto it=previews.find(id);it!=previews.end()) return it->second;
    if(previews.size()>=256) previews.clear();
    auto text=read(id).substr(0,160);
    return previews[id]=text.substr(0,text.find_first_of(L"\r\n"));
}

void positionEditor() {
    RECT row{},client{};
    GetClientRect(list,&client);
    bool visible=page==3 && editingRow && selected>=0 &&
        SendMessage(list,LB_GETITEMRECT,selected+line,LPARAM(&row))!=LB_ERR &&
        row.top>=0 && row.bottom<=client.bottom;
    MapWindowPoints(list,panel,(POINT*)&row,2);
    auto place=[&](HWND h,int x,int y,int w,int height) {
        if(!visible) ShowWindow(h,SW_HIDE);
        else SetWindowPos(h,HWND_TOP,x,y,w,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    };
    place(editor,row.left+12,row.top+25,row.right-row.left-104,45);
    place(GetDlgItem(panel,learnId),row.right-86,row.top+18,39,40);
    place(erase,row.right-43,row.top+18,39,40);
}

LRESULT CALLBACK listProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR) {
    if(msg==WM_LBUTTONDOWN) {
        auto hit=SendMessage(h,LB_ITEMFROMPOINT,0,lp);
        if(!HIWORD(hit) && LOWORD(hit)<SendMessage(h,LB_GETCOUNT,0,0)) {
            SendMessage(h,LB_SETCURSEL,LOWORD(hit),0);
            SendMessage(panel,WM_COMMAND,MAKEWPARAM(listId,LBN_SELCHANGE),LPARAM(h));
            if(editingRow) {
                POINT pt{LOWORD(lp),HIWORD(lp)};
                MapWindowPoints(h,editor,&pt,1);
                RECT bounds;
                GetClientRect(editor,&bounds);
                if(PtInRect(&bounds,pt)) {
                    auto pos=LOWORD(SendMessage(editor,EM_CHARFROMPOS,0,MAKELPARAM(pt.x,pt.y)));
                    SendMessage(editor,EM_SETSEL,pos,pos);
                }
            }
        }
        return 0;
    }
    auto r=DefSubclassProc(h,msg,wp,lp);
    if(msg==WM_VSCROLL || msg==WM_MOUSEWHEEL || msg==LB_SETTOPINDEX || msg==WM_KEYDOWN)
        {positionEditor(); InvalidateRect(h,nullptr,FALSE);}
    return r;
}

void populate() {
    int count=int(ids.size())+max(0,int(lines.size())-1);
    if(SendMessage(list,LB_GETCOUNT,0,0)!=count)
        SendMessage(list,LB_SETCOUNT,count,0);
    if(SendMessage(list,LB_GETCURSEL,0,0)!=selected+line)
        SendMessage(list,LB_SETCURSEL,selected+line,0);
    InvalidateRect(list,nullptr,FALSE);
    EnableWindow(erase,selected>=0 && (!busy || current!=recording));
    EnableWindow(editor,selected>=0);
    bool locked=busy && !recording.empty() && current==recording;
    SendMessage(editor,EM_SETREADONLY,locked,0);
    EnableWindow(GetDlgItem(panel,learnId),selected>=0 && !locked);
    positionEditor();
}

void showLine(int n) {
    line=n;
    original=lines.empty()?L"":lines[line];
    SetWindowText(editor,original.c_str());
    SendMessage(editor,EM_SETMODIFY,FALSE,0);
    populate();
}

void openText(int index,const wstring& text,int initialLine=0) {
    selected=index;
    current=index<0?L"":ids[index];
    lines.clear();
    if(index>=0) {
        size_t start=0;
        for(;;) {
            auto stop=text.find_first_of(L"\r\n",start);
            lines.push_back(text.substr(start,stop-start));
            if(stop==wstring::npos) break;
            start=stop+1;
            if(text[stop]==L'\r' && start<text.size() && text[start]==L'\n') ++start;
        }
    }
    showLine(initialLine);
}

void load(int index) {
    if(index<0 || index>=int(ids.size())) openText(-1,L"");
    else openText(index,read(ids[index]));
}

void selectRow(int row) {
    if(row<0) return;
    if(selected>=0 && row>=selected) {
        if(row<selected+int(lines.size())) {showLine(row-selected);return;}
        row-=int(lines.size())-1;
    }
    load(row);
}

struct Token {size_t start,end;};
vector<Token> tokens(const wstring& s) {
    vector<Token> out;
    for (size_t i=0;i<s.size();) {
        if (iswspace(s[i])) {++i;continue;}
        size_t start=i;
        while(i<s.size() && !iswspace(s[i])) ++i;
        out.push_back({start,i});
    }
    return out;
}

// Only learn short substitutions. Insertions, deletions and long rewrites
// still belong in history, but are poor evidence for a dictionary rule.
int learn(const wstring& before,const wstring& after) {
    auto a=tokens(before), b=tokens(after);
    size_t left=0, right=0;
    auto part=[](const wstring& s,Token t){return wstring_view(s).substr(t.start,t.end-t.start);};
    while (left<min(a.size(),b.size()) && part(before,a[left])==part(after,b[left])) ++left;
    while (left+right<min(a.size(),b.size()) &&
           part(before,a[a.size()-1-right])==part(after,b[b.size()-1-right])) ++right;
    if (left+right==a.size() || left+right==b.size() ||
        a.size()-left-right>5 || b.size()-left-right>5) return 0;
    auto phrase=[&](const wstring& s,const vector<Token>& v){
        size_t first=v[left].start,last=v[v.size()-1-right].end;
        while(first<last && iswpunct(s[first])) ++first;
        while(last>first && iswpunct(s[last-1])) --last;
        return s.substr(first,last-first);
    };
    Entry rule{phrase(before,a),phrase(after,b)};
    if(rule.heard.empty() || rule.spelling.empty() || rule.heard==rule.spelling ||
       rule.heard.size()>100 || rule.spelling.size()>100 ||
       (rule.heard+rule.spelling).find_first_of(L"\r\n\t")!=wstring::npos) return 0;
    auto entries=dictionary;
    auto it=find_if(entries.begin(),entries.end(),[&](const auto& e){return sameText(e.pattern(),rule.heard);});
    if (it==entries.end()) entries.push_back(rule);
    else *it=rule;
    if(!storeDictionary(move(entries))) return -1;
    return 1;
}

bool saveEdits() {
    if(page!=3 || current.empty() || !SendMessage(editor,EM_GETMODIFY,0,0)) return true;
    wstring text(GetWindowTextLength(editor)+1,0);
    text.resize(GetWindowText(editor,text.data(),int(text.size())));
    if(text==original) {
        SendMessage(editor,EM_SETMODIFY,FALSE,0);
        return true;
    }
    wstring full;
    for(int i=0;i<int(lines.size());++i) {
        if(i) full+=L"\r\n";
        full+=i==line?text:lines[i];
    }
    if (trimmed(text).empty() || !write(current,full)) {
        notice=L"Enter text and retry saving.";
        InvalidateRect(panel,nullptr,FALSE);
        return false;
    }
    int learned=learn(original,text);
    int savedLine=line;
    previews.erase(current);
    openText(selected,full,savedLine);
    SendMessage(editor,EM_SETMODIFY,FALSE,0);
    notice=learned==1?L"Saved and learned.":learned<0?L"Saved. Could not learn correction.":L"Line saved.";
    InvalidateRect(panel,nullptr,FALSE);
    return true;
}

bool leaveEditor() {
    if (saveEdits()) return true;
    if (MessageBox(panel,L"Your edit could not be saved. Discard the edit and keep the original dictation?",
                   L"JustMoan",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return false;
    SetWindowText(editor,original.c_str());
    SendMessage(editor,EM_SETMODIFY,FALSE,0);
    return true;
}

bool storeConfirmed(bool final=false) {
    Words phrases;
    {
        lock_guard guard(transcriptLock);
        phrases=liveWords;
    }
    wstring text;
    for(auto& phrase:phrases) {
        if(!text.empty()) text+=L"\r\n";
        text+=trimmed(phrase);
    }
    if(text.empty()) return true;
    bool first=recording.empty();
    if(first) recording=timestamp();
    bool saved=write(recording,text);
    previews.erase(recording);
    if(first) {
        ids.insert(ids.begin(),recording);
        if(selected>=0) ++selected;
    }
    if(pendingLine>=0 && final) {
        editingRow=true;
        openText(0,text,min(pendingLine,int(phrases.size())-1));
        pendingLine=-1;
        SetFocus(editor);
    } else if(!editingRow && pendingLine<0 && (first || final || current==recording)) {
        openText(0,text,final?0:int(phrases.size())-1);
        if(final) SendMessage(list,LB_SETTOPINDEX,0,0);
    } else populate();
    InvalidateRect(panel,nullptr,FALSE);
    return saved;
}

// Limit disk reads per timer tick so navigation can interrupt a long search.
void findBatch() {
    for(int batch=0;batch<8 && remaining>0;++batch) {
        int index=cursor;
        cursor=(cursor+1)%int(ids.size());
        --remaining;
        auto text=read(ids[index]);
        int length=0;
        int pos=FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,
            text.c_str(),int(text.size()),query.c_str(),int(query.size()),&length,nullptr,nullptr,0);
        if(pos<0) continue;
        cancelFind();
        int n=0,start=0;
        for(int i=0;i<pos;++i) {
            if(text[i]==L'\r' || text[i]==L'\n') {
                if(text[i]==L'\r' && text[i+1]==L'\n') ++i;
                ++n;
                start=i+1;
            }
        }
        editingRow=true;
        openText(index,text,n);
        SetFocus(editor);
        SendMessage(editor,EM_SETSEL,pos-start,pos-start+length);
        SendMessage(editor,EM_SCROLLCARET,0,0);
        notice=L"Match selected. Type the correct spelling.";
        InvalidateRect(panel,nullptr,FALSE);
        return;
    }
    if(!remaining) {
        cancelFind();
        notice=L"No match. Try a nearby word or the spelling you saw.";
        InvalidateRect(panel,nullptr,FALSE);
    }
}
}
