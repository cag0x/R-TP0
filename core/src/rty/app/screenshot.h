#pragma once
/// @file
/// Screenshots of windows and images, as PNG files, for tests over IPC. GDI+ must be running: the app starts it.
#include <windows.h>
#include <string>

namespace rty {

/// @addtogroup app
/// @{

/// Saves what hwnd shows (frame included) as a PNG. The window must be visible. For tests over IPC.
/// @param hwnd The window.
/// @param path The PNG file; replaced if it exists.
/// @return True if it was saved.
bool save_screenshot(HWND hwnd, const std::wstring& path);

/// Saves a 32-bit premultiplied DIB section (like render::Image) as a PNG, transparency included.
/// @param dib The DIB section.
/// @param path The PNG file; replaced if it exists.
/// @return True if it was saved.
bool save_dib_png(HBITMAP dib, const std::wstring& path);

/// @}

}  // namespace rty
