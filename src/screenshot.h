#pragma once
#include <windows.h>
#include <string>

namespace rty {

// Saves what hwnd shows (frame included) as a PNG. The window must be visible. For tests over IPC.
bool save_screenshot(HWND hwnd, const std::wstring& path);

// Saves a 32-bit premultiplied DIB section (like render::Image) as a PNG, transparency included.
bool save_dib_png(HBITMAP dib, const std::wstring& path);

}  // namespace rty
