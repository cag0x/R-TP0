/// @file
/// @brief The app icon (the logo, cmake/Icon.cmake) on a window: its title bar, the taskbar and Alt-Tab.
#pragma once

/// The icon's resource id in app.rc (Explorer shows the first icon of an exe, this one).
#define RTY_IDI_APP 1
#define RTY_IDI_TRAY_WARNING 2  ///< the tray icon with a warning's badge (cmake/Icon.cmake)
#define RTY_IDI_TRAY_ERROR 3    ///< with an error's badge: R-TP0 can't listen
#define RTY_IDI_TRAY_UPDATE 4   ///< with an update's badge

#ifndef RC_INVOKED
#include <windows.h>
#include <commctrl.h>

namespace rty::app {

/// @addtogroup app
/// @{

/// Gives @p wnd the app icon at the sizes for its DPI: the small one in the title bar (16 px at 100 %, the logo's
/// hand-drawn frame), the big one for Alt-Tab and the taskbar. Frees the icons it replaces, so it can run again
/// when the DPI changes.
/// @param wnd a top-level window with a title bar
inline void set_app_icon(HWND wnd) {
    const UINT dpi = GetDpiForWindow(wnd);
    const HINSTANCE inst = GetModuleHandleW(nullptr);
    const struct {
        WPARAM which;
        int metric;
    } kinds[] = {{ICON_SMALL, SM_CXSMICON}, {ICON_BIG, SM_CXICON}};
    for (const auto& k : kinds) {
        const int px = GetSystemMetricsForDpi(k.metric, dpi);
        HICON icon = nullptr;
        if (FAILED(LoadIconWithScaleDown(inst, MAKEINTRESOURCEW(RTY_IDI_APP), px, px, &icon))) continue;
        if (auto old = reinterpret_cast<HICON>(SendMessageW(wnd, WM_SETICON, k.which, reinterpret_cast<LPARAM>(icon))))
            DestroyIcon(old);
    }
}

/// @}

}  // namespace rty::app
#endif
