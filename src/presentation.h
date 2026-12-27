#pragma once
#include "bridge.h"
#include "system_checks.h"
#include <windows.h>
#include <string>

namespace riff {
constexpr int design_width = 720;
constexpr int design_height = 588;
constexpr wchar_t version[] = L"0.1.0-beta.1";
constexpr wchar_t product[] = L"Riffmaster Bridge";

struct View {
    SystemChecks system;
    Status status{};
    bool active = false;
    bool closing = false;
    bool guide = false;
    bool light = false;
    bool high_contrast = false;
    std::wstring note;
};

enum class Command : int { connect = 101, guide, theme };
RECT button_bounds(Command command);
std::wstring caption(const View& view, Command command);
bool can_press(const View& view, Command command);
void draw_panel(HDC dc, int width, int height, const View& view, bool preview = false);
void draw_button(HDC dc, int width, int height, const View& view, Command command,
                 bool pressed, bool focused, bool hovered);
}
