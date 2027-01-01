#pragma once
#include <cmath>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

namespace {
constexpr COLORREF canvas = RGB(12,18,24), ink = RGB(246,246,253);
constexpr COLORREF secondary = RGB(159,177,188);
constexpr int panelWidth = 484, panelHeight = 532;
constexpr COLORREF lilac=RGB(102,236,205), fieldColor=RGB(26,35,43);
void label(HDC dc, RECT box, const wchar_t* str, HFONT font, COLORREF color, UINT align=DT_LEFT) {
    SelectObject(dc,font);
    SetTextColor(dc,color);
    SetBkMode(dc,TRANSPARENT);
    DrawText(dc,str,-1,&box,DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | align);
}

void pill(HDC dc, RECT box, COLORREF color, int radius) {
    if (!radius) { SetDCBrushColor(dc,color);FillRect(dc,&box,HBRUSH(GetStockObject(DC_BRUSH)));return; }
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::GraphicsPath shape;
    int d = 2*radius;
    shape.AddArc(box.left,box.top,d,d,180,90);
    shape.AddArc(box.right-d,box.top,d,d,270,90);
    shape.AddArc(box.right-d,box.bottom-d,d,d,0,90);
    shape.AddArc(box.left,box.bottom-d,d,d,90,90);
    shape.CloseFigure();
    Gdiplus::SolidBrush brush(Gdiplus::Color(255,GetRValue(color),GetGValue(color),GetBValue(color)));
    g.FillPath(&brush,&shape);
}

HFONT iconFont(int size) {
    static HFONT nav=CreateFont(-21,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe MDL2 Assets");
    static HFONT mic=CreateFont(-44,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe MDL2 Assets");
    return size==44?mic:nav;
}

void drawDial(HDC dc,bool down) {
    using namespace Gdiplus;
    COLORREF accent=finishing?RGB(255,188,82):busy?RGB(255,103,90):lilac;
    {
        Graphics g(dc);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        Color c(255,GetRValue(accent),GetGValue(accent),GetBValue(accent));
        Pen dim(Color(255,52,70,78),2.f),lit(c,2.f);
        for(int i=0;i<80;i++) {
            float a=i*.07853982f;
            float r=i%5?93.f:88.f;
            g.DrawLine(i%5?&dim:&lit,100+r*cosf(a),100+r*sinf(a),100+97*cosf(a),100+97*sinf(a));
        }
        Pen ring(c,3.f);
        g.DrawArc(&ring,19,19,162,162,135,270);
        SolidBrush face(Color(down?100:46,c.GetR(),c.GetG(),c.GetB()));
        g.FillEllipse(&face,26,26,148,148);
        Pen edge(Color(110,c.GetR(),c.GetG(),c.GetB()),1.f);
        g.DrawEllipse(&edge,26,26,148,148);
    }
    if(busy) pill(dc,{84,66,116,98},accent,5);
    else label(dc,{0,56,200,110},L"\uE720",iconFont(44),accent,DT_CENTER);
    label(dc,{0,111,200,141},finishing?L"SAVING":busy?L"STOP":L"START",bold,accent,DT_CENTER);
}

void drawPanel(HDC dc, RECT area) {
    FillRect(dc,&area,panelBrush);
    // A compact five-stroke microphone mark doubles as the app icon.
    for (int i=0;i<5;i++) {
        int x=28+i*6;
        int h=3+(i==2?10:i==1||i==3?5:0);
        pill(dc,{x,34-h,x+4,34+h},lilac,2);
    }
    label(dc,{67,9,289,55},L"JustMoan",heading,ink);
    pill(dc,{28,68,456,69},RGB(40,54,64),0);
    if(page==0) {
        for(int i=0;i<17;++i) {
            int h=2+int((busy?min(42.f,peak/230.f):22.f)*fabs(sin(i*1.32))*i/17);
            for(int x:{28+6*i,453-6*i})
                pill(dc,{x,202-h,x+3,202+h},busy?RGB(255,103,90):RGB(43+i*3,92+i*7,91+i*6),1);
        }
        RECT statusBox{26,306,458,357};
        SelectObject(dc,bodyFont);
        SelectObject(dc,bold);
        SetTextColor(dc,ink);
        SetBkMode(dc,TRANSPARENT);
        RECT lines=statusBox;
        DrawText(dc,statusText.c_str(),-1,&lines,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
        statusBox.top+=max(0L,(51-lines.bottom+lines.top)/2);
        DrawText(dc,statusText.c_str(),-1,&statusBox,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);
        label(dc,{28,379,87,436},L"文 A",bold,lilac);
        pill(dc,{28,445,456,446},RGB(40,54,64),0);
        label(dc,{28,449,65,506},L"\uE765",iconFont(21),secondary);
        label(dc,{64,449,210,506},L"Shortcut",bodyFont,ink);
        auto message=notice.empty() && !shortcut && !busy ? L"Shortcut unavailable. Choose another." : notice.c_str();
        label(dc,{12,501,472,530},message,smallFont,lilac,DT_CENTER|DT_END_ELLIPSIS);
    } else if(page==2) {
        pill(dc,{28,98,456,198},fieldColor,16);
        label(dc,{46,116,345,150},L"Start with Windows",bold,ink);
        label(dc,{46,150,345,176},L"Open minimized at sign-in",smallFont,secondary);
        pill(dc,{28,216,456,316},fieldColor,16);
        label(dc,{46,234,345,268},L"Hide recording indicator",bold,ink);
        label(dc,{46,268,345,294},notchMode==Hidden?L"Indicator hidden":L"Auto-hide after 1.5 seconds",smallFont,secondary);
        pill(dc,{28,334,456,434},fieldColor,16);
        label(dc,{46,352,345,386},L"Automatic updates",bold,ink);
        label(dc,{46,386,345,412},(wstring(L"GitHub releases  ·  v")+version).c_str(),smallFont,secondary);
        label(dc,{25,449,459,501},notice.c_str(),smallFont,lilac,DT_CENTER);
    } else {
        const auto mint=RGB(111,232,197);
        if(busy) {
            label(dc,{28,79,305,117},L"Confirmed phrases",bold,mint);
        } else {
            pill(dc,{28,79,394,117},fieldColor,11);
        }
        if(history::ids.empty())
            label(dc,{28,220,456,290},L"Your first recording will appear here.",bodyFont,secondary,DT_CENTER);
        label(dc,{28,507,456,532},notice.c_str(),smallFont,secondary,DT_CENTER|DT_END_ELLIPSIS);
    }
}

void paint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC dc=BeginPaint(hwnd,&ps);
    RECT area;
    GetClientRect(hwnd,&area);
    HDC memory=CreateCompatibleDC(dc);
    auto bitmap=CreateCompatibleBitmap(dc,area.right,area.bottom);
    auto old=SelectObject(memory,bitmap);
    drawPanel(memory,area);
    BitBlt(dc,0,0,area.right,area.bottom,memory,0,0,SRCCOPY);
    SelectObject(memory,old);
    DeleteObject(bitmap);
    DeleteDC(memory);
    EndPaint(hwnd,&ps);
}

void renderControl(const DRAWITEMSTRUCT& item) {
    auto dc=item.hDC;
    auto box=item.rcItem;
    bool down=item.itemState&ODS_SELECTED;
    FillRect(dc,&box,(item.CtlID==startupId || item.CtlID==modeId || item.CtlID==updateId)?fieldBrush:panelBrush);
    int id=int(item.CtlID);
    if(id==history::listId) {
        int row=int(item.itemID);
        if(row<0) return;
        bool active=item.itemState&ODS_SELECTED;
        pill(dc,box,active?fieldColor:RGB(18,26,34),0);
        int index=row;
        int offset=row-history::selected;
        bool expanded=history::selected>=0 && offset>=0 && offset<int(history::lines.size());
        if(expanded) index=history::selected;
        else if(history::selected>=0 && offset>0) index-=int(history::lines.size())-1;
        if(index<0 || index>=int(history::ids.size())) return;
        auto stamp=history::ids[index];
        if(stamp.size()>=17) {
            stamp[14]=L':';
            stamp=stamp.substr(5,5)+L"  "+stamp.substr(12,5);
        }
        if(expanded && history::lines.size()>1) stamp+=L"   ·   "+to_wstring(offset+1)+L"/"+to_wstring(history::lines.size());
        label(dc,{12,box.top+2,box.right-90,box.top+24},stamp.c_str(),smallFont,active?lilac:secondary);
        pill(dc,{0,box.bottom-1,box.right,box.bottom},RGB(43,56,65),0);
        if(active) pill(dc,{0,box.top+5,4,box.bottom-5},lilac,2);
        if(!active || !history::editingRow) {
            label(dc,{box.right-48,box.top,box.right-5,box.bottom},L"\uE70F",iconFont(21),lilac,DT_CENTER);
            auto text=history::previewFor(row);
            RECT content{12,box.top+25,box.right-48,box.bottom-5};
            SelectObject(dc,bodyFont);
            SetTextColor(dc,ink);
            DrawText(dc,text.c_str(),-1,&content,DT_WORDBREAK|DT_END_ELLIPSIS|DT_NOPREFIX);
        }
    } else if (id>=firstTab && id<firstTab+4) {
        bool chosen=id-firstTab==page;
        SetDCBrushColor(dc,canvas);
        FillRect(dc,&box,HBRUSH(GetStockObject(DC_BRUSH)));
        if(chosen || down) pill(dc,box,RGB(24,65,64),10);
        label(dc,box,id==firstTab?L"\uE720":id==firstTab+3?L"\uE7BE":L"\uE713",iconFont(21),chosen?lilac:secondary,DT_CENTER);
    } else if(id==startupId || id==modeId || id==updateId) {
        bool on=id==updateId?autoUpdate:id==startupId?autostart:notchMode==Hidden;
        pill(dc,{22,5,90,37},on?RGB(80,224,181):RGB(84,87,105),16);
        int x=on?61:25;
        pill(dc,{x,8,x+26,34},down?secondary:ink,13);
    } else if(id==learnId || id==history::eraseId || id==history::findId) {
        auto color=id==learnId?RGB(83,238,156):id==history::eraseId?RGB(255,132,137):lilac;
        FillRect(dc,&box,id==history::findId?panelBrush:fieldBrush);
        pill(dc,box,down?RGB(56,76,83):id==learnId?RGB(18,65,48):RGB(38,49,59),10);
        label(dc,box,id==learnId?L"\uE73E":id==history::eraseId?L"\uE74D":L"\uE721",iconFont(21),color,DT_CENTER);
    } else if(id!=recordId && id!=languageId) {
        bool primary=id==learnId;
        COLORREF shade=primary ? lilac : RGB(37,49,59);
        COLORREF color=primary ? RGB(26,21,47) : id==history::eraseId ? RGB(255,154,159) : ink;

        if(id==history::stopId) {shade=RGB(255,151,156);color=canvas;}

        if(id==keyId && captureKey) shade=RGB(24,65,64);
        if(down) shade=primary?RGB(62,189,161):RGB(72,71,94);
        if(item.itemState&ODS_DISABLED) color=RGB(135,135,151);
        pill(dc,box,shade,12);
        wchar_t caption[96]{};
        GetWindowText(item.hwndItem,caption,96);
        if(id==keyId && !captureKey) {
            label(dc,{box.right-42,0,box.right-6,box.bottom},L"\uE70F",iconFont(21),lilac,DT_CENTER);
            box.right-=36;
        }
        label(dc,box,caption,bodyFont,color,DT_CENTER|DT_END_ELLIPSIS);
    } else if (item.CtlID==languageId) {
        bool closed=item.itemState&ODS_COMBOBOXEDIT;
        if(closed) pill(dc,box,RGB(37,49,59),10);
        else if(down) { SetDCBrushColor(dc,RGB(197,186,255)); FillRect(dc,&box,HBRUSH(GetStockObject(DC_BRUSH))); }
        wchar_t name[96]{};
        if(item.itemID!=UINT(-1)) SendMessage(languageBox,CB_GETLBTEXT,item.itemID,LPARAM(name));
        box.left+=12;
        label(dc,box,name,bodyFont,down && !closed ? RGB(15,16,24) : ink);
    } else {
        drawDial(dc,down);
    }
    if (id!=recordId && id!=history::listId && (item.itemState&ODS_FOCUS) && !(item.itemState&ODS_NOFOCUSRECT)) {
        RECT focus=item.rcItem;
        InflateRect(&focus,-6,-6);
        DrawFocusRect(dc,&focus);
    }
}

// Keep the system combo box for keyboard navigation and the drop-down list.
WNDPROC originalLanguageProc;
LRESULT CALLBACK languageProc(HWND box, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT || msg == WM_PRINTCLIENT) {
        PAINTSTRUCT ps{};
        HDC dc = msg==WM_PAINT ? BeginPaint(box,&ps) : HDC(wp);
        RECT rect;
        GetClientRect(box,&rect);
        FillRect(dc,&rect,panelBrush);
        pill(dc,rect,RGB(37,49,59),10);
        wchar_t text[64]{};
        GetWindowText(box,text,64);
        int mid=rect.bottom/2;
        int x=rect.right-18;
        {
            Gdiplus::Graphics g(dc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::Pen pen(Gdiplus::Color(255,191,193,221),1.7f);
            g.DrawLine(&pen,x-4,mid-2,x,mid+2);
            g.DrawLine(&pen,x,mid+2,x+4,mid-2);
        }
        label(dc,{12,0,x-7,rect.bottom},text,bodyFont,IsWindowEnabled(box)?ink:secondary);
        if (GetFocus()==box) {
            InflateRect(&rect,-4,-4);
            DrawFocusRect(dc,&rect);
        }
        if(msg==WM_PAINT) EndPaint(box,&ps);
        return 0;
    }
    auto value=CallWindowProc(originalLanguageProc,box,msg,wp,lp);
    if(msg==WM_SETFOCUS || msg==WM_KILLFOCUS || msg==CB_SETCURSEL || msg==WM_ENABLE)
        InvalidateRect(box,nullptr,FALSE);
    return value;
}
}
