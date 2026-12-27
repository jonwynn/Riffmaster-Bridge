#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <array>
#include <cwchar>
#include <memory>
#include <string>
#include "presentation.h"

namespace riff {
namespace {
constexpr wchar_t window_class[] = L"RiffmasterBridgeDesktop";
constexpr wchar_t owner_name[] = L"Local\\RiffmasterBridge.SingleVirtualController";
constexpr UINT_PTR input_timer = 1, system_timer = 2;
constexpr UINT start_now = WM_APP + 20;
constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
constexpr Command controls[] = {Command::connect,Command::guide,Command::theme};

bool high_contrast() {
    HIGHCONTRASTW hc{};
    hc.cbSize = sizeof(hc);
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) &&
        (hc.dwFlags & HCF_HIGHCONTRASTON);
}

std::wstring fault_text(const Status& s) {
    std::wstring why;
    switch (s.phase) {
    case Phase::runtime_error: why = L"GameInput could not start. Install or repair Microsoft GameInput 4.1.327."; break;
    case Phase::input_error: why = L"Windows could not register the guitar. Reconnect the receiver, then retry."; break;
    case Phase::driver_error: why = L"Check ViGEmBus and free up an Xbox controller slot. Then retry."; break;
    case Phase::output_error: why = L"Windows lost the virtual controller. Check ViGEmBus and start again."; break;
    case Phase::overflow: why = L"The input queue filled. The virtual controller was released. Start again."; break;
    case Phase::cleanup_error: why = L"Windows did not confirm removal. Close this app and check game controllers."; break;
    default: return {};
    }
    if (s.error) {
        wchar_t code[20]{};
        swprintf_s(code,L" (0x%08X)",s.error);
        why += code;
    }
    return why;
}

void place_window(HWND window, UINT dpi, const RECT* suggestion) {
    RECT box{0,0,MulDiv(design_width,int(dpi),96),MulDiv(design_height,int(dpi),96)};
    AdjustWindowRectExForDpi(&box,style,FALSE,0,dpi);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(suggestion ? MonitorFromRect(suggestion,MONITOR_DEFAULTTONEAREST) :
             MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&mi);
    const auto& r=mi.rcWork;
    int w=box.right-box.left, h=box.bottom-box.top;
    const int limit_x=r.right-r.left, limit_y=r.bottom-r.top;
    if (limit_x>0 && limit_y>0 && (h>limit_y || w>limit_x)) {
        const double scale=(std::min)(double(limit_y-8)/h,double(limit_x-8)/w);
        w=int(w*scale); h=int(h*scale);
    }
    const int x=suggestion ? suggestion->left : r.left+(limit_x-w)/2;
    const int y=suggestion ? suggestion->top : r.top+(limit_y-h)/2;
    SetWindowPos(window,nullptr,(std::max)(int(r.left),(std::min)(x,int(r.right)-w)),
        (std::max)(int(r.top),(std::min)(y,int(r.bottom)-h)),w,h,SWP_NOACTIVATE|SWP_NOZORDER);
}

class App {
    HWND window_ = nullptr;
    HANDLE lease_ = nullptr;
    View view_;
    std::unique_ptr<Bridge> bridge_;
    bool prompt_ = false;
    HDC back_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    int width_ = 0, height_ = 0;

    HWND button(Command c) const { return GetDlgItem(window_,int(c)); }
    void clear_buffer() {
        if (previous_) SelectObject(back_,previous_);
        if (bitmap_) DeleteObject(bitmap_);
        if (back_) DeleteDC(back_);
        previous_ = nullptr;
        bitmap_ = nullptr;
        back_ = nullptr;
    }

    void paint() {
        PAINTSTRUCT ps{};
        HDC dc=BeginPaint(window_,&ps);
        RECT bounds{};
        GetClientRect(window_,&bounds);
        if (bounds.right && bounds.bottom) {
            if (!back_ || bounds.right!=width_ || bounds.bottom!=height_) {
                clear_buffer();
                width_=bounds.right; height_=bounds.bottom;
                back_=CreateCompatibleDC(dc);
                bitmap_=CreateCompatibleBitmap(dc,width_,height_);
                if (bitmap_ && back_) previous_=SelectObject(back_,bitmap_);
                else clear_buffer();
            }
            if (back_) {
                draw_panel(back_,width_,height_,view_);
                BitBlt(dc,0,0,width_,height_,back_,0,0,SRCCOPY);
            } else draw_panel(dc,width_,height_,view_);
        }
        EndPaint(window_,&ps);
    }
    void refresh() {
        if (IsIconic(window_)) return;
        for (const auto c: controls) {
            auto b=button(c);
            const auto title=caption(view_,c);
            wchar_t old[80]{};
            GetWindowTextW(b,old,int(std::size(old)));
            if (title != old) SetWindowTextW(b,title.c_str());
            EnableWindow(b,can_press(view_,c) && !prompt_);
            InvalidateRect(b,nullptr,FALSE);
        }
        InvalidateRect(window_,nullptr,FALSE);
    }
    void apply_theme() {
        view_.high_contrast=high_contrast();
        BOOL dark=!view_.light && !view_.high_contrast;
        DwmSetWindowAttribute(window_,20,&dark,sizeof(dark));
        refresh();
    }
    void layout() {
        RECT r{};
        GetClientRect(window_,&r);
        if (!r.right || !r.bottom) return;
        for (auto c:controls) {
            const auto b=button_bounds(c);
            MoveWindow(button(c),MulDiv(b.left,r.right,design_width),MulDiv(b.top,r.bottom,design_height),
                       MulDiv(b.right-b.left,r.right,design_width),MulDiv(b.bottom-b.top,r.bottom,design_height),TRUE);
        }
        refresh();
    }

    void release() {
        if (bridge_) {
            bridge_->request_stop();
            bridge_.reset();
        }
        if (lease_) { CloseHandle(lease_); lease_=nullptr; }
        view_.active=false;
        view_.closing=false;
        KillTimer(window_,input_timer);
    }

    void stop() {
        if (!bridge_) return;
        view_.closing=true;
        bridge_->request_stop();
        refresh();
    }

    void start() {
        if (prompt_ || view_.closing || bridge_) return;
        view_.system=inspect();
        const auto& s=view_.system;
        view_.note.clear();
        if (s.gate()!=Gate::ok) {refresh(); return;}
        if (!s.admin) {
            prompt_=true; refresh();
            unsigned code=0;
            bool success=request_admin(code);
            prompt_=false;
            if (success) {DestroyWindow(window_);return;}
            view_.note=code==ERROR_CANCELLED?L"Windows approval was cancelled. Select Start bridge to try again." :
                                      L"Windows could not start the elevated bridge. Check your account permissions.";
        } else {
            lease_=CreateMutexW(nullptr,FALSE,owner_name);
            if (!lease_ || GetLastError()==ERROR_ALREADY_EXISTS) {
                if (lease_) CloseHandle(lease_);
                lease_=nullptr;
                view_.note=L"Another bridge may already be active. Keep only one copy open.";
            } else {
                view_.status={};
                try {
                    bridge_=std::make_unique<Bridge>();
                    view_.active=true;
                    SetTimer(window_,input_timer,40,nullptr);
                } catch (...) {
                    release();
                    view_.note=L"The input worker could not start. Close other copies and try again.";
                }
            }
        }
        refresh();
    }

    void update_live() {
        if (!bridge_) return;
        const auto old=view_.status;
        view_.status=bridge_->status();
        if (bridge_->finished()) {
            view_.status=bridge_->status();
            view_.note=fault_text(view_.status);
            release();
            view_.system=inspect();
            refresh(); return;
        }
        if (old.phase!=view_.status.phase || old.slot!=view_.status.slot) refresh();
        else if (!view_.guide && !IsIconic(window_) && old.sent!=view_.status.sent) {
            RECT r{};
            GetClientRect(window_,&r);
            r.top=MulDiv(310,r.bottom,design_height);
            r.bottom=MulDiv(530,r.bottom,design_height);
            InvalidateRect(window_,&r,FALSE);
        }
    }

    void scan() {
        auto now=inspect();
        if (now==view_.system) return;
        view_.system=std::move(now);
        if (view_.active && (view_.system.mapper || view_.system.game==Mode::native_game)) stop();
        if (!view_.active && view_.system.gate()!=Gate::ok) view_.note.clear();
        refresh();
    }

    void click(Command c) {
        if (prompt_ || !can_press(view_,c)) return;
        if (c==Command::theme) {
            view_.light=!view_.light;
            if (!save_light_preference(view_.light))
                MessageBoxW(window_,L"The theme changed for this session. Windows could not save the preference.",product,MB_ICONINFORMATION);
            apply_theme();
        } else if (c==Command::guide) {
            view_.guide=!view_.guide; refresh();
        } else if (c==Command::connect) {
            if (bridge_) {stop();return;}
            view_.system=inspect();
            if (view_.system.gate()==Gate::native_game) {DestroyWindow(window_);return;}
            if (view_.system.gate()!=Gate::ok) {view_.note.clear();view_.guide=!view_.guide;refresh();return;}
            start();
        }
    }

public:
    ~App(){release();clear_buffer();}
    LRESULT handle(HWND w,UINT m,WPARAM wp,LPARAM lp) {
        switch (m) {
        case WM_CREATE: {
            window_=w;
            view_.system=inspect();
            view_.light=read_light_preference();
            for(auto c:controls) {
                HWND b=CreateWindowExW(0,L"BUTTON",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,
                      0,0,0,0,w,reinterpret_cast<HMENU>(static_cast<INT_PTR>(c)),GetModuleHandleW(nullptr),nullptr);
                if (!b) return -1;
            }
            apply_theme();
            SetTimer(w,system_timer,2200,nullptr);
            return 0;
        }
        case WM_SIZE: if (wp!=SIZE_MINIMIZED) layout(); return 0;
        case WM_DPICHANGED: place_window(w,HIWORD(wp),reinterpret_cast<RECT*>(lp));return 0;
        case WM_SETTINGCHANGE: case WM_THEMECHANGED: case WM_SYSCOLORCHANGE:
            if (window_) apply_theme();
            break;
        case WM_DRAWITEM: {
            auto d=reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
            if (d->CtlType!=ODT_BUTTON) break;
            POINT pt{};GetCursorPos(&pt);
            draw_button(d->hDC,d->rcItem.right,d->rcItem.bottom,view_,Command(d->CtlID),
                   bool(d->itemState & ODS_SELECTED),bool((d->itemState & ODS_FOCUS) && !(d->itemState & ODS_NOFOCUSRECT)),
                   WindowFromPoint(pt)==d->hwndItem);
            return TRUE;
        }
        case WM_PAINT: paint();return 0;
        case WM_ERASEBKGND:return 1;
        case WM_TIMER:
            if (wp==system_timer && !prompt_) scan();
            if (wp==input_timer) update_live();
            return 0;
        case WM_COMMAND:
            if (HIWORD(wp)==BN_CLICKED && lp) click(Command(LOWORD(wp)));
            return 0;
        case start_now: if (admin_mode()) start();return 0;
        case WM_POWERBROADCAST:
            if (wp==PBT_APMSUSPEND) {release();view_.note=L"Windows went to sleep. Start the bridge again when you are ready.";refresh();}
            return TRUE;
        case WM_ENDSESSION: if (wp) release();return 0;
        case WM_CLOSE: if(!prompt_) DestroyWindow(w);return 0;
        case WM_DESTROY:
            KillTimer(w,system_timer);
            release();
            clear_buffer();
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(w,m,wp,lp);
    }
};

LRESULT CALLBACK dispatch(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    if (msg==WM_NCCREATE) {
        auto cs=reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto app=reinterpret_cast<App*>(GetWindowLongPtrW(w,GWLP_USERDATA));
    return app?app->handle(w,msg,wp,lp):DefWindowProcW(w,msg,wp,lp);
}
}
int run(HINSTANCE instance,int show,bool connect) {
    WNDCLASSEXW cls{};
    cls.cbSize=sizeof(cls);
    cls.hInstance=instance;
    cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(100));
    cls.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(100),IMAGE_ICON,16,16,LR_DEFAULTCOLOR));
    cls.lpszClassName=window_class;
    cls.lpfnWndProc=dispatch;
    if (!RegisterClassExW(&cls)) return 2;
    App app;
    HWND w=CreateWindowExW(0,window_class,product,style,CW_USEDEFAULT,CW_USEDEFAULT,
                           design_width,design_height,nullptr,nullptr,instance,&app);
    if (!w) return 3;
    place_window(w,GetDpiForWindow(w),nullptr);
    ShowWindow(w,show);
    UpdateWindow(w);
    if (connect) PostMessageW(w,start_now,0,0);
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)>0) {
        if (msg.message==WM_KEYDOWN && msg.wParam==VK_RETURN && GetFocus() && IsChild(w,GetFocus())) {
            SendMessageW(GetFocus(),BM_CLICK,0,0);
            continue;
        }
        if (!IsDialogMessageW(w,&msg)) { TranslateMessage(&msg);DispatchMessageW(&msg); }
    }
    if (cls.hIconSm) DestroyIcon(cls.hIconSm);
    return 0;
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    SetDllDirectoryW(L"");
    const bool connect=wcscmp(args,L"--connect")==0;
    if (*args && !connect) return 4;
    INITCOMMONCONTROLSEX controls{sizeof(INITCOMMONCONTROLSEX),ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    const auto com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    Gdiplus::GdiplusStartupInput config;
    ULONG_PTR token{};
    if (Gdiplus::GdiplusStartup(&token,&config,nullptr)!=Gdiplus::Ok) return 5;
    const int status=riff::run(instance,show,connect);
    Gdiplus::GdiplusShutdown(token);
    if (SUCCEEDED(com)) CoUninitialize();
    return status;
}
