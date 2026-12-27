#include "presentation.h"
#include <gdiplus.h>
#include <algorithm>
#include <array>
#include <cwchar>
#include <string>

namespace riff {
using namespace Gdiplus;
using std::wstring;
using std::to_wstring;

RECT button_bounds(Command command) {
    switch (command) {
    case Command::theme: return {598,23,694,63};
    case Command::guide: return {496,23,586,63};
    default: return {516,126,672,174};
    }
}

wstring caption(const View& v, Command c) {
    if (c == Command::guide) return v.guide ? L"Inputs" : L"Guide";
    if (c == Command::theme) return v.high_contrast ? L"Contrast" : (v.light ? L"Dark mode" : L"Light mode");
    if (v.closing) return L"Stopping…";
    if (v.active) return L"Stop bridge";
    if (v.system.gate() == Gate::native_game) return L"Close bridge";
    if (v.system.gate() != Gate::ok) return v.guide ? L"Show inputs" : L"Show guide";
    return L"Start bridge";
}
bool can_press(const View& v, Command c) {
    if (c == Command::theme) return !v.high_contrast;
    return c != Command::connect || !v.closing;
}

namespace {
using Ink = unsigned;
struct Palette {
    Ink base, panel, inset, edge, primary, secondary, accent, on_accent, warn, off;
};
Ink system_color(int entry) {
    const auto c = GetSysColor(entry);
    return (unsigned(GetRValue(c)) << 16) | (unsigned(GetGValue(c)) << 8) | GetBValue(c);
}
Palette colors(const View& v) {
    if (v.high_contrast) {
        const Ink bg = system_color(COLOR_WINDOW), fg = system_color(COLOR_WINDOWTEXT);
        return {bg,bg,bg,fg,fg,fg,system_color(COLOR_HIGHLIGHT),system_color(COLOR_HIGHLIGHTTEXT),fg,fg};
    }
    if (v.light) return {0xf1f4f8,0xffffff,0xf3f6fa,0xd5dde7,0x112437,0x41556a,0x006e5c,0xffffff,0x974a14,0x657486};
    return {0x0d121b,0x171f2d,0x101723,0x2d3b4e,0xf3f7fb,0xb5c3d5,0x65ebc0,0x082a24,0xffbf7b,0x95a9c1};
}
Color ink(Ink c) { return Color(0xff000000u | c); }
struct Surface {
    Graphics& g;
    Palette p;
    bool hc, light;
    Surface(Graphics& gfx, const View& v) : g(gfx), p(colors(v)), hc(v.high_contrast), light(v.light) {
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
        g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
    }
    Ink emphasis() const { return hc ? p.primary : p.accent; }
    void box(float x,float y,float w,float h,float r,Ink fill,Ink border) {
        if (w <= 0 || h <= 0) return;
        float d = (std::min)({w,h,2*r});
        GraphicsPath path;
        if (d <= 1) path.AddRectangle(RectF(x,y,w,h));
        else {
            path.AddArc(x,y,d,d,180.f,90.f);
            path.AddArc(x+w-d,y,d,d,270.f,90.f);
            path.AddArc(x+w-d,y+h-d,d,d,0.f,90.f);
            path.AddArc(x,y+h-d,d,d,90.f,90.f);
            path.CloseFigure();
        }
        SolidBrush b(ink(fill));
        g.FillPath(&b,&path);
        if (border != fill) {
            Pen pen(ink(border),1.f);
            g.DrawPath(&pen,&path);
        }
    }
    void line(float x,float y,float x2,float y2,Ink c,float width=1.f) {
        Pen pen(ink(c),width);pen.SetStartCap(LineCapRound);pen.SetEndCap(LineCapRound);
        g.DrawLine(&pen,x,y,x2,y2);
    }
    void text(const wstring& str,float x,float y,float w,float h,float size,
              Ink c,bool bold=false,int align=0,bool wrap=false) {
        Font font(L"Segoe UI",size,bold ? FontStyleBold : FontStyleRegular,UnitPixel);
        StringFormat f;
        f.SetAlignment(static_cast<StringAlignment>(align));
        f.SetLineAlignment(StringAlignmentCenter);
        f.SetTrimming(StringTrimmingEllipsisCharacter);
        if (!wrap) f.SetFormatFlags(StringFormatFlagsNoWrap);
        SolidBrush b(ink(c));
        g.DrawString(str.c_str(),-1,&font,RectF(x,y,w,h),&f,&b);
    }
    void logo() {
        GraphicsPath path;
        path.AddBezier(26.f,28.f,28.f,11.f,76.f,11.f,77.f,28.f);
        path.AddBezier(77.f,28.f,79.f,42.f,61.f,68.f,52.f,68.f);
        path.AddBezier(52.f,68.f,42.f,68.f,25.f,43.f,26.f,28.f);
        SolidBrush b(ink(p.accent));g.FillPath(&b,&path);
        line(41,31,41,41,p.on_accent,4);
        line(48,29,48,49,p.on_accent,4);
        line(55,29,55,45,p.on_accent,4);
        line(62,31,62,38,p.on_accent,4);
    }
    void check(float x,float y,bool ok) {
        if (ok) {
            line(x,y+2,x+4,y+6,emphasis(),2);
            line(x+4,y+6,x+11,y-3,emphasis(),2);
        } else {
            line(x+5,y-5,x+5,y+1,p.warn,2);
            line(x+5,y+5,x+5,y+5.7f,p.warn,2);
        }
    }
    void button(const View& v,Command c,float x,float y,float w,float h,bool press,bool focus,bool hover) {
        const bool action = c==Command::connect;
        const bool enabled = can_press(v,c);
        Ink fill=action && enabled ? (v.active && !hc ? p.warn : p.accent) : p.panel;
        Ink fg=enabled ? (action ? p.on_accent : p.primary) : p.off;
        if (action && v.active && light && !hc) fg=0xffffff;
        if (press && enabled) {fill=p.primary;fg=p.base;}
        box(x+1,y+1,w-2,h-2,9,fill,focus||hover ? p.primary : action ? fill : p.edge);
        text(caption(v,c),x,y,w,h,action ? 15.f : 13.f,fg,true,1);
        if(focus) {Pen pen(ink(fg),1.f);pen.SetDashStyle(DashStyleDot);g.DrawRectangle(&pen,x+6,y+6,w-12,h-12);}
    }
};

struct Message {wstring title, description; bool warn=false;};
Message describe(const View& v) {
    if (v.closing) return {L"Disconnecting",L"Releasing all buttons and removing the virtual controller."};
    if (!v.note.empty()) return {L"Bridge stopped",v.note,true};
    if (v.active) {
        switch(v.status.phase) {
        case Phase::waiting:
            return {L"Waiting for the guitar",L"Plug in the Xbox receiver and turn on the guitar. Both lights should stay steady."};
        case Phase::multiple:
            return {L"Choose one guitar",L"Leave one Xbox Riffmaster receiver connected. Mapping will resume automatically.",true};
        case Phase::attaching:
            return {L"Connecting",L"Creating the virtual Xbox 360 controller."};
        case Phase::ready:
            return {L"Press a fret",L"The virtual controller is ready. Tap Green to check the connection."};
        case Phase::live:
            return {L"Bridge running",L"Keep this window open. In Clone Hero 1.0, press the three-line Menu button to join."};
        default:
            return {L"Starting the bridge",L"Connecting to Windows GameInput."};
        }
    }
    switch(v.system.gate()) {
    case Gate::native_game:
        return {L"Native support detected",L"Close the bridge. Click inside Clone Hero 1.1 and press Menu on the guitar."};
    case Gate::mapper:
        return {L"Close RB4InstrumentMapper",L"Two mappers can send duplicate notes. Close the other mapper, then return here.",true};
    case Gate::runtime:
        return {L"Update Microsoft GameInput",L"Use GameInput 4.1.327 or later for background guitar input. See the included setup guide.",true};
    case Gate::developer:
        return {L"Check Developer Mode",L"Background Xbox reports require this Windows setting on the tested PC. Review the guide first.",true};
    case Gate::bus:
        return {L"ViGEmBus is missing",L"This driver provides the virtual Xbox controller. Check the guide before installing it.",true};
    case Gate::receiver:
        return {L"Check the receiver driver",L"Windows needs the Xbox Gaming Device driver for this receiver. See the setup guide.",true};
    case Gate::multiple:
        return {L"Two receivers detected",L"Leave one Xbox Riffmaster receiver connected before starting the bridge.",true};
    default:
        if (v.system.receivers == 0)
            return {L"Connect your receiver",L"Plug in the wireless Xbox receiver and turn on the guitar. The USB cable alone is insufficient."};
        if (v.system.admin) return {L"Ready to connect",L"Start the bridge, then press Menu on the guitar in Clone Hero 1.0."};
        return {L"Ready to connect",L"Start the bridge and approve the Windows prompt. Keep Clone Hero running normally."};
    }
}

void checks(Surface& a,const SystemChecks& s) {
    a.box(26,222,668,72,12,a.p.panel,a.p.edge);
    const auto one = [&](int i,const wstring& label,const wstring& value,bool ok) {
        float x=26.f+i*167.f;
        if (i) a.line(x,237,x,279,a.p.edge);
        a.text(label,x+16,231,145,20,13,a.p.secondary);
        a.check(x+19,269,ok);
        a.text(value,x+35,254,128,29,15,ok?a.p.primary:a.p.warn,true);
    };
    one(0,L"Xbox receiver",s.receivers < 0?L"Check USB":s.wrong_driver?L"Check driver":s.receivers==1?L"Detected":s.receivers==0?L"Unplugged":L"Multiple",s.receivers==1 && !s.wrong_driver);
    one(1,L"GameInput",s.installed.empty()?L"Missing":s.installed,s.runtime);
    one(2,L"Developer Mode",s.developer?L"On":L"Off",s.developer);
    one(3,L"ViGEmBus",s.driver?L"Installed":L"Missing",s.driver);
}

void inputs(Surface& a,const View& v) {
    const auto& s=v.status;
    const auto& f=s.current;
    const bool live=v.active && s.phase==Phase::live;
    const Ink swatches[]={0x4ce192,0xff6479,0xffcf48,0x60adff,0xff994b};
    const Ink daytime[]={0x08743c,0xb12842,0x825800,0x165abd,0x9f4b00};
    const wchar_t* names[]={L"Green",L"Red",L"Yellow",L"Blue",L"Orange"};
    a.text(L"Guitar input",43,321,170,28,18,a.p.primary,true);
    wstring counts=to_wstring(s.sent)+L" reports";
    if(s.bad) counts+=L"   /   "+to_wstring(s.bad)+L" invalid";
    if(s.slot) counts=L"XInput slot "+to_wstring(s.slot)+L"   /   "+counts;
    a.text(counts,220,323,455,24,13,s.bad?a.p.warn:a.p.secondary,false,2);
    for(int i=0;i<5;i++){
        const bool on=live && (f.frets&(1<<i));
        const Ink accent=a.hc?a.p.primary:a.light?daytime[i]:swatches[i];
        const Ink fg=on?(a.hc?a.p.on_accent:0x10151e):accent;
        const Ink fill=on?(a.hc?a.p.accent:swatches[i]):a.p.inset;
        const float x=45+i*128.f;
        a.box(x,361,118,50,9,fill,on?fill:a.p.edge);
        a.text(names[i],x,361,118,44,15,fg,true,1);
        if (!on) a.line(x+39,403,x+79,403,accent,3.f);
        else a.line(x+39,403,x+79,403,fg,3.f);
    }
    const wchar_t* controls[]={L"Up",L"Down",L"Menu",L"View"};
    constexpr unsigned mask[]={1,2,16,32};
    for(int i=0;i<4;i++) {
        const bool held=live && (f.buttons&mask[i]);
        float x=45+160.f*i;
        wstring label=controls[i];
        if (i<2) label+=L"   "+to_wstring(i?s.down:s.up);
        a.box(x,423,150,35,7,held?a.p.accent:a.p.inset,held?a.p.accent:a.p.edge);
        a.text(label,x,423,150,35,14,held?a.p.on_accent:a.p.primary,true,1);
    }
    const auto bar=[&](float x,const wchar_t* label,uint8_t val) {
        const Ink fg=a.emphasis();
        a.text(label,x,476,92,24,14,a.p.secondary,true);
        a.box(x+82,484,164,9,4,a.p.inset,a.p.edge);
        if(live && val) a.box(x+82,484,164.f*val/255.f,9,4,fg,fg);
        a.text(live?to_wstring((val*100+127)/255)+L"%":L"—",x+248,476,54,24,14,a.p.primary,true,2);
    };
    bar(45,L"Whammy",f.bar);
    bar(371,L"Tilt",f.angle);
}
void guide(Surface& a) {
    a.text(L"Setup for Clone Hero 1.0",43,320,585,29,18,a.p.primary,true);
    const wchar_t* steps[]={
        L"Use the Xbox wireless receiver. Turn on the guitar and wait for both lights to stay steady. Close RB4InstrumentMapper.",
        L"Check GameInput 4.1.327, Developer Mode and ViGEmBus. Read START HERE before changing Windows settings or installing a driver.",
        L"Start the bridge and approve Windows. Open Clone Hero normally, then press Menu. If needed, use Space, Assign Controller and press Green.",
        L"Keep the bridge open during play. Stop it before using 1.1, which supports the Xbox Riffmaster directly."
    };
    for (int i=0;i<4;i++){
        float y=352+41.f*i;
        a.text(to_wstring(i+1),42,y+2,24,24,15,a.emphasis(),true,1);
        a.text(steps[i],75,y,598,39,13,a.p.primary,false,0,true);
    }
}
}

void draw_panel(HDC dc, int width, int height, const View& v, bool preview) {
    Graphics graphics(dc);
    graphics.ScaleTransform(float(width)/design_width,float(height)/design_height);
    Surface a(graphics,v);
    graphics.Clear(ink(a.p.base));
    a.logo();
    a.text(product,89,12,396,37,25,a.p.primary,true);
    a.text(L"Xbox guitar for Clone Hero 1.0",90,46,396,24,14,a.p.secondary);
    a.box(26,86,668,120,14,a.p.panel,a.p.edge);
    const auto msg=describe(v);
    const auto accent=msg.warn?a.p.warn:a.emphasis();
    a.text(v.active?L"VIRTUAL CONTROLLER":L"CONNECTION",44,98,423,19,11,accent,true);
    a.text(msg.title,43,118,454,34,21,a.p.primary,true);
    a.text(msg.description,43,151,451,43,14,a.p.secondary,false,0,true);
    checks(a,v.system);
    a.box(26,310,668,217,14,a.p.panel,a.p.edge);
    if(v.guide) guide(a); else inputs(a,v);
    const auto hint = v.guide ? L"Created by jonw_CH   /   Independent utility" :
                      v.active ? L"Stop the bridge before opening Clone Hero 1.1." :
                      L"Clone Hero 1.1 supports this guitar directly. Leave the bridge off.";
    a.text(hint,25,541,540,29,13,a.p.secondary);
    a.text(version,566,541,129,29,13,a.p.secondary,false,2);
    if (preview) {
        for (Command c : {Command::guide, Command::theme, Command::connect}) {
            auto r=button_bounds(c);
            a.button(v,c,float(r.left),float(r.top),float(r.right-r.left),float(r.bottom-r.top),false,false,false);
        }
    }
}

void draw_button(HDC dc,int w,int h,const View& v,Command c,bool pressed,bool focused,bool hover){
    const auto r=button_bounds(c);
    const float bw=float(r.right-r.left),bh=float(r.bottom-r.top);
    Graphics graphics(dc);
    graphics.ScaleTransform(w/bw,h/bh);
    Surface a(graphics,v);
    SolidBrush bg(ink(c==Command::connect?a.p.panel:a.p.base));
    graphics.FillRectangle(&bg,0.f,0.f,bw,bh);
    a.button(v,c,0,0,bw,bh,pressed,focused,hover);
}
}
