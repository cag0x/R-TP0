/// @file
/// Implementation of rty/app/overlay.h.
/// @ingroup app
#include "rty/app/overlay.h"
#include <windowsx.h>
#include <utility>
#include "rty/core/logging.h"

namespace rty::app {

static const logging::Logger s_log("Overlay");  ///< the overlays' logger; not shown

void set_through(HWND w, bool through) {
    if (!w) return;
    LONG_PTR ex = GetWindowLongPtrW(w, GWL_EXSTYLE), want = through ? ex | WS_EX_TRANSPARENT : ex & ~WS_EX_TRANSPARENT;
    if (want != ex) SetWindowLongPtrW(w, GWL_EXSTYLE, want);
}

void show_image(HWND hwnd, POINT pos, const render::Image& image) {
    POINT origin{0, 0};
    SIZE size{image.width, image.height};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, image.bitmap);
    if (!UpdateLayeredWindow(hwnd, screen, &pos, &size, mem, &origin, 0, &blend, ULW_ALPHA))
        LOG_ERROR(s_log, "UpdateLayeredWindow failed: %lu", GetLastError());
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

void Overlay::open(Options options) {
    if (hwnd_) return;
    options_ = std::move(options);
    const bool clicks = options_.press || options_.release;
    HINSTANCE inst = GetModuleHandleW(nullptr);
    if (clicks) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = proc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursor(nullptr, options_.hand ? IDC_HAND : IDC_ARROW);
        wc.lpszClassName = options_.name;
        RegisterClassW(&wc);
    }
    DWORD ex = WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    if (options_.through) ex |= WS_EX_TRANSPARENT;
    hwnd_ = CreateWindowExW(ex, options_.name, options_.title, WS_POPUP, 0, 0, 0, 0, options_.owner, nullptr, inst,
                            nullptr);
    if (!hwnd_)
        LOG_ERROR(s_log, "can't make the window: %lu", GetLastError());
    else if (clicks)
        SetWindowLongPtrW(hwnd_, GWLP_USERDATA, (LONG_PTR)this);
}

void Overlay::show(const render::Image& image, POINT pos, HWND below) {
    if (!image.bitmap) return;
    if (!hwnd_) {
        DeleteObject(image.bitmap);
        return;
    }
    DeleteObject(picture_.bitmap);
    picture_ = image;
    pos_ = pos;
    show_image(hwnd_, pos, image);
    SetWindowPos(hwnd_, below ? below : HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void Overlay::hide() {
    if (hwnd_) ShowWindow(hwnd_, SW_HIDE);
}

LRESULT CALLBACK Overlay::proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    auto* self = (Overlay*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (self && (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP)) {
        int x = GET_X_LPARAM(lp), y = GET_Y_LPARAM(lp);
        if (msg == WM_LBUTTONDOWN && self->options_.press && self->options_.press(x, y)) SetCapture(hwnd);
        if (msg == WM_LBUTTONUP) {
            if (GetCapture() == hwnd) ReleaseCapture();
            if (self->options_.release) self->options_.release(x, y);
        }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

}  // namespace rty::app
