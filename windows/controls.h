#pragma once

void switchPage(int next) {
    if(next==1) return;
    bool enteringLearn=next==3 && page!=3;
    if (page==3 && next!=3 && !history::leaveEditor()) return;
    if (captureKey) {
        captureKey=false;
        refreshShortcut();
    }
    if(next!=3) {history::editingRow=false;history::pendingLine=-1;}
    page=next;
    history::layout();
    notice.clear();
    for (int i=0;i<4;++i) if(tabs[i]) InvalidateRect(tabs[i],nullptr,FALSE);
    auto visible=[](HWND child,bool on){ShowWindow(child,on ? SW_SHOWNA : SW_HIDE);};
    visible(languageBox,page==0);
    visible(recordButton,page==0);
    visible(history::list,page==3);
    if(enteringLearn && !history::ids.empty() && history::selected!=0) history::load(0);
    if(enteringLearn) SendMessage(history::list,LB_SETTOPINDEX,0,0);
    history::positionEditor();
    visible(keyButton,page==0);
    visible(startupButton,page==2);
    visible(modeToggle,page==2);
    visible(updateButton,page==2);
    if(page==3) SetFocus(history::editingRow?editor:history::list);
    else if(page==0) SetFocus(recordButton);
    RedrawWindow(panel,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}

void showReview(bool show) {
    switchPage(show ? 3 : 0);
}

void command(int id,int action) {
    if(id==history::searchId && (action==EN_CHANGE || action==EN_SETFOCUS || action==EN_KILLFOCUS)) {
        history::cancelFind();
        if(action==EN_CHANGE) history::cursor=0;
        notice.clear();
        InvalidateRect(panel,nullptr,FALSE);
        return;
    }
    if(id==104 && (action==EN_SETFOCUS || action==EN_KILLFOCUS)) InvalidateRect(panel,nullptr,FALSE);
    if(id==104 && action==EN_CHANGE) history::cancelFind();
    if(id==history::listId && action==LBN_SELCHANGE) {
        history::cancelFind();
        auto index=int(SendMessage(history::list,LB_GETCURSEL,0,0));
        int oldSize=int(history::lines.size());
        if (history::saveEdits()) {
            if(index>history::selected+history::line)
                index+=int(history::lines.size())-oldSize;
            history::editingRow=false;
            history::pendingLine=-1;
            history::selectRow(index);
            notice.clear();
            if(busy && history::current==history::recording) {
                history::pendingLine=history::line;
                toggle();
            } else {
                history::editingRow=true;
                history::positionEditor();
                SetFocus(editor);
            }
        } else history::populate();
        InvalidateRect(panel,nullptr,FALSE);
        return;
    }
    if (id==languageId) {
        InvalidateRect(languageBox,nullptr,FALSE);
        if (action==CBN_SELCHANGE) {
            int row=int(SendMessage(languageBox,CB_GETCURSEL,0,0));
            if (row>=0 && row<int(size(languages)))
                saveSetting(L"Language",winrt::to_hstring(languages[row].code).c_str());
        }
        return;
    }
    if (action!=BN_CLICKED) return;
    if (id>=firstTab && id<firstTab+4) {
        switchPage(id-firstTab);
        return;
    }
    if (id==recordId) {toggle(true);return;}
    if (busy && ((id==history::eraseId && history::current==history::recording) || id==keyId)) return;
    notice.clear();
    history::cancelFind();
    switch (id) {
    case history::stopId: if(busy) toggle(); return;
    case history::findId: {
        if(!history::saveEdits()) break;
        wchar_t term[121]{};
        GetWindowText(history::search,term,121);
        history::query=trimmed(term);
        if(history::query.empty()) {SetFocus(history::search);notice=L"Enter a name or word to find.";break;}
        history::remaining=int(history::ids.size());
        if(history::cursor>=history::remaining) history::cursor=0;
        notice=L"Searching recordings…";
        SetTimer(panel,79,10,nullptr);
        break;
    }
    case learnId:
        if(history::saveEdits()) {
            int row=history::selected+history::line;
            if(row+1<SendMessage(history::list,LB_GETCOUNT,0,0)) {
                history::editingRow=true;
                history::selectRow(row+1);
                notice.clear();
            } else {
                history::editingRow=false;
                history::positionEditor();
            }
            SetFocus(history::editingRow?editor:history::list);
        }
        break;
    case history::eraseId:
        if (!history::current.empty() && MessageBox(panel,L"Delete this entire recording, including all its lines?",L"JustMoan",MB_YESNO|MB_DEFBUTTON2)==IDYES) {
            error_code ec;
            if (filesystem::remove(history::directory/(history::current+L".jm"),ec)) {
                history::editingRow=false;
                erase(history::ids,history::current);
                history::previews.erase(history::current);
                history::load(min(history::selected,int(history::ids.size())-1));
            } else notice=L"Could not delete dictation.";
        }
        break;
    case keyId:
        captureKey=!captureKey;
        notice=captureKey ? L"Press your new keys together. Esc cancels." : L"";
        refreshShortcut();
        break;
    case updateId:
        if(saveSetting(L"AutoUpdate",autoUpdate?L"0":L"1")) {
            autoUpdate=!autoUpdate;
            notice=autoUpdate?L"Checking GitHub...":L"Automatic updates off";
            InvalidateRect(updateButton,nullptr,FALSE);
            checkUpdates();
        } else notice=L"Could not save update preference.";
        break;
    case modeId:
        if(saveSetting(L"NotchMode",notchMode==Hidden?L"0":L"2")) {
            notchMode=notchMode==Hidden?AutoHide:Hidden;
            if(busy) applyNotchMode();
            InvalidateRect(modeToggle,nullptr,FALSE);
        } else notice=L"Could not save indicator mode.";
        break;
    case startupId:
        if (setStartup(!autostart)) {
            autostart=!autostart;
            SetWindowText(startupButton,autostart?L"On":L"Off");
            InvalidateRect(startupButton,nullptr,FALSE);
        } else notice=L"Windows could not change the startup setting.";
        break;
    }
    InvalidateRect(panel,nullptr,FALSE);
}

void initPreferences(wstring_view args) {
    loadDictionary();
    auto mode=readSetting(L"NotchMode");
    notchMode=mode==L"2"?Hidden:AutoHide;
    auto saved=wcstoul(readSetting(L"Shortcut").c_str(),nullptr,10);
    if (saved && LOWORD(saved) && !(HIWORD(saved)&~(MOD_CONTROL|MOD_ALT|MOD_SHIFT))) {
        letter=LOWORD(saved);
        modifiers=HIWORD(saved);
    }
    shortcut=RegisterHotKey(panel,hotId,modifiers|MOD_NOREPEAT,letter);
    refreshShortcut();
    autostart=!readSetting(L"JustMoan",runKey).empty();
    if (readSetting(L"Initialized").empty()) {
        if (setStartup(true)) {
            autostart=true;
            saveSetting(L"Initialized",L"1");
        } else notice=L"Windows could not enable startup. Check Settings.";
    } else if (autostart) setStartup(true);
    SetWindowText(startupButton,autostart?L"On":L"Off");


    switchPage(0);
    status(L"Ready to dictate");
}
