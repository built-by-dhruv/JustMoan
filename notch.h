#pragma once

// The stop target becomes interactive without activating the overlay.
namespace {
constexpr UINT stopFromNotch=WM_APP+6;
bool notchHover, closeHover;
bool micReady;
enum NotchMode { AutoHide, Hidden };
int notchMode=AutoHide;
constexpr int modeId=160;
HWND modeToggle{};
bool collapsed;
ULONGLONG expandUntil,hoverSince;

void hideNotch() {
    KillTimer(indicator,1);
    ShowWindow(indicator,SW_HIDE);
    closeHover=notchHover=collapsed=false;
    SetWindowLongPtr(indicator,GWL_EXSTYLE,GetWindowLongPtr(indicator,GWL_EXSTYLE)|WS_EX_TRANSPARENT);
}

// A brief dwell avoids opening the notch while crossing browser tabs.
void updateHover(int x,int y,ULONGLONG now,bool dragging) {
    bool inside=x>=12 && x<226 && y>=0 && y<48;
    if(collapsed) {
        if(!dragging && x>=65 && x<173 && y>=0 && y<7) {
            if(!hoverSince) hoverSince=now;
            if(now-hoverSince>=200) collapsed=false;
        } else hoverSince=0;
    }
    notchHover=!collapsed && inside && !dragging;
    if(notchHover) expandUntil=max(expandUntil,now+300ULL);
    if(!collapsed && notchMode==AutoHide && now>=expandUntil && !notchHover) {
        collapsed=true;
        hoverSince=0;
    }
    bool over=notchHover && x>=183 && x<=211 && y>=10 && y<=38;
    if(over!=closeHover) {
        closeHover=over;
        auto flags=GetWindowLongPtr(indicator,GWL_EXSTYLE);
        SetWindowLongPtr(indicator,GWL_EXSTYLE,over ? flags & ~WS_EX_TRANSPARENT : flags | WS_EX_TRANSPARENT);
    }
}

float bars[13]{};
Gdiplus::Color waveformColor(float t,BYTE alpha=255) {
    return Gdiplus::Color(alpha,BYTE(103+120*t+0.5f),BYTE(224-84*t+0.5f),255);
}

// Top-down premultiplied pixels for UpdateLayeredWindow.
void drawStrip(DWORD* pixels,int width) {
    float strength=*max_element(bars,bars+13);
    for(int x=width/2-56;x<width/2+56;++x) {
        float dx=x+.5f-width*.5f;
        float t=min(1.f,(56.f-fabsf(dx))/28.f);
        float fade=t*t*(3.f-2.f*t);
        float u=(dx+56.f)/112.f;
        float p=12.f*u;
        int i=int(p);
        float level=bars[i]+(bars[i+1]-bars[i])*(p-i);
        auto color=waveformColor(u+(1-2*u)*level);
        // Lift the tips toward the bezel and fade the halo into the desktop.
        float thickness=(1.85f+.45f*level)*fade;
        float radius=(2.7f+2.4f*strength)*(.45f+.55f*fade);
        for(int y=0;y<16;++y) {
            float core=clamp(thickness-y,0.f,1.f);
            float distance=max(0.f,y+.5f-thickness)/radius;
            float halo=(39.f+55.f*strength)*expf(-distance*distance);
            DWORD a=DWORD(fade*(core*(211.f+44.f*level)+(1-core)*halo)+.5f);
            pixels[y*width+x]=(a<<24)|(((color.GetRed()*a+127)/255)<<16)|
                (((color.GetGreen()*a+127)/255)<<8)|a;
        }
    }
}
int notchX, notchY;

void drawNotch() {
    using namespace Gdiplus;
    if (!IsWindowVisible(indicator)) return;
    constexpr int width = 238, height = 52;
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
    void* pixels{};
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!bitmap) { DeleteDC(dc); return; }
    auto old = SelectObject(dc, bitmap);
    if(collapsed) {
        fill_n(static_cast<DWORD*>(pixels),width*height,0u);
        drawStrip(static_cast<DWORD*>(pixels),width);
    } else {
        Bitmap surface(width, height, width * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(pixels));
        Graphics g(&surface);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.Clear(Color(0,0,0,0));
        GraphicsPath shape;
        shape.AddBezier(0,0, 16,0, 8,24, 20,38);
        shape.AddBezier(20,38, 26,46, 35,48, 46,48);
        shape.AddLine(46,48,192,48);
        shape.AddBezier(192,48, 203,48, 212,46, 218,38);
        shape.AddBezier(218,38, 230,24, 222,0, 238,0);
        shape.CloseFigure();
        SolidBrush black(Color(255,8,9,13)), white(Color(255,248,249,255));
        g.FillPath(&black, &shape);
        SolidBrush dot(finishing ? Color(255,180,160,255) : Color(255,255,102,65));
        g.FillEllipse(&dot, 33,19,10,10);
        FontFamily family(L"Segoe UI");
        Gdiplus::Font font(&family, 15, FontStyleRegular, UnitPixel);
        const wchar_t* state = finishing ? L"Finishing" : paused ? L"Review" :
            !micReady ? L"Starting" : L"Listening";
        g.DrawString(state, -1, &font, PointF(50,13), &white);
        Pen line(Color(255,120,214,255), 3.2f);
        line.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        for (int i = 0; i < (notchHover ? 9 : 13); ++i) {
            line.SetColor(waveformColor(i/12.f));
            float x = 133.f + i*5.f;
            float h = 0.6f + 10.f*bars[i];
            g.DrawLine(&line,x,24.f-h,x,24.f+h);
        }
        if (notchHover && !finishing) {
            SolidBrush circle(closeHover ? Color(255,230,77,86) : Color(255,56,57,67));
            g.FillEllipse(&circle,183,10,28,28);
            Pen cross(Color(255,255,255,255),2.f);
            cross.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
            g.DrawLine(&cross,193,20,201,28);
            g.DrawLine(&cross,201,20,193,28);
        }
    }
    POINT position{notchX,notchY}, origin{};
    SIZE size{width,height};
    BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    UpdateLayeredWindow(indicator,nullptr,&position,&size,dc,&origin,0,&blend,ULW_ALPHA);
    SelectObject(dc,old);
    DeleteObject(bitmap);
    DeleteDC(dc);
}

LRESULT CALLBACK notchProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_NCHITTEST) return closeHover ? HTCLIENT : HTTRANSPARENT;
    if (msg == WM_SETCURSOR && closeHover) {
        SetCursor(LoadCursor(nullptr,IDC_HAND));
        return TRUE;
    }
    if (msg == WM_LBUTTONDOWN && closeHover && !finishing) {
        PostMessage(panel,stopFromNotch,0,0);
        return 0;
    }
    if (msg == WM_TIMER) {
        if(!IsWindowVisible(hwnd)) return 0;
        POINT mouse{};
        if(!GetCursorPos(&mouse)) return 0;
        bool wasCollapsed=collapsed;
        updateHover(mouse.x-notchX,mouse.y-notchY,GetTickCount64(),GetAsyncKeyState(VK_LBUTTON)<0);

        if(collapsed!=wasCollapsed) SetTimer(hwnd,1,collapsed?60:50,nullptr);
        move(bars+1,bars+13,bars);
        float amplitude = finishing ? 0.f : min(1.f, sqrtf(peak / 12000.f));
        bars[12] = 0.4f*bars[11] + 0.6f*amplitude;
        drawNotch();
        return 0;
    }
    return DefWindowProc(hwnd,msg,wp,lp);
}

HWND createNotch(HINSTANCE instance) {
    WNDCLASS wc{};
    wc.hInstance = instance;
    wc.lpfnWndProc = notchProc;
    wc.lpszClassName = L"JustMoanNotch";
    RegisterClass(&wc);
    return CreateWindowEx(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        wc.lpszClassName,L"JustMoan dictation",WS_POPUP,0,0,238,52,nullptr,nullptr,instance,nullptr);
}

void applyNotchMode() {
    hideNotch();
    if(notchMode==Hidden || finishing) return;
    hoverSince=0;
    expandUntil=GetTickCount64()+1500;
    SetWindowPos(indicator,HWND_TOPMOST,notchX,notchY,238,52,SWP_NOACTIVATE | SWP_SHOWWINDOW);
    drawNotch();
    SetTimer(indicator,1,50,nullptr);
}

void showNotch(HWND active) {
    MONITORINFO monitor{sizeof(MONITORINFO)};
    GetMonitorInfo(MonitorFromWindow(active,MONITOR_DEFAULTTOPRIMARY),&monitor);
    notchX=(monitor.rcMonitor.left+monitor.rcMonitor.right)/2-119;
    notchY=monitor.rcMonitor.top;
    micReady=false;
    fill_n(bars,13,0.f);
    applyNotchMode();
}
}
