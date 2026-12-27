// Render the actual panel into an offscreen bitmap. No window or controller is created.
#include "presentation.h"
#include <gdiplus.h>
#include <cstdio>
#include <string>

int wmain(int argc, wchar_t** argv) {
    if(argc != 3) return 1;
    Gdiplus::GdiplusStartupInput config;
    ULONG_PTR token{};
    if (Gdiplus::GdiplusStartup(&token,&config,nullptr) != Gdiplus::Ok) return 2;
    const int mode = _wtoi(argv[1]);
    const int w = mode == 4 ? 900 : 720, h = mode == 4 ? 735 : 588;
    auto dc = CreateCompatibleDC(nullptr);
    BITMAPINFO image{};
    image.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    image.bmiHeader.biWidth=w;
    image.bmiHeader.biHeight=-h;
    image.bmiHeader.biPlanes=1;
    image.bmiHeader.biBitCount=32;
    void* raw{};
    HBITMAP bmp=CreateDIBSection(dc,&image,DIB_RGB_COLORS,&raw,nullptr,0);
    if (!bmp) return 3;
    auto old=SelectObject(dc,bmp);
    riff::View v;
    v.system={riff::Mode::none,false,false,true,true,true,false,1,L"4.1.327"};
    if (mode == 1 || mode == 4) {
        v.active=true;
        v.status.phase=riff::Phase::live;
        v.status.played=31;
        v.status.current.frets=13;
        v.status.current.buttons=2;
        v.status.current.angle=35;
        v.status.current.bar=192;
        v.status.up=148;
        v.status.down=157;
        v.status.sent=22017;
        v.status.slot=1;
    }
    if (mode == 2) {v.light=true; v.guide=true; v.system.runtime=false; v.system.installed=L"3.1.26100";v.system.developer=false;}
    if (mode == 3) {v.high_contrast=true;v.system.game=riff::Mode::native_game;}
    if (mode == 4) v.light=true;
    if (mode == 5) {v.system.driver=false;v.system.receivers=0;v.system.developer=false;}
    riff::draw_panel(dc,w,h,v,true);
    SelectObject(dc,old);
    CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
    int rc;
    {Gdiplus::Bitmap result(bmp,nullptr);rc=int(result.Save(argv[2],&png,nullptr));}
    DeleteObject(bmp);
    DeleteDC(dc);
    Gdiplus::GdiplusShutdown(token);
    return rc;
}
