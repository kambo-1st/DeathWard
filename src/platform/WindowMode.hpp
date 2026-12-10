#pragma once
#include "raylib.h"

namespace dw {
inline void toggleDesktopFullscreen() {
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
    // GNOME keeps its dock/panel above an undecorated desktop-sized window.
    // Use the window manager's fullscreen request at the monitor's current mode.
    // Keep this process-wide: New Visitor replaces Game while the window lives on.
    static Rectangle windowed{0, 0, 1440, 900};
    if (IsWindowFullscreen()) {
        ToggleFullscreen();
        SetWindowSize(int(windowed.width), int(windowed.height));
        SetWindowPosition(int(windowed.x), int(windowed.y));
        return;
    }
    if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) ToggleBorderlessWindowed();
    const int monitor = GetCurrentMonitor();
    const int width = GetMonitorWidth(monitor), height = GetMonitorHeight(monitor);
    if (width <= 0 || height <= 0) return;
    const Vector2 position = GetWindowPosition();
    windowed = {position.x, position.y, float(GetScreenWidth()), float(GetScreenHeight())};
    const Vector2 origin = GetMonitorPosition(monitor);
    SetWindowPosition(int(origin.x), int(origin.y));
    SetWindowSize(width, height);
    ToggleFullscreen();
#else
    ToggleBorderlessWindowed();
#endif
}
}
