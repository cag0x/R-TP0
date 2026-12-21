#pragma once
// The app's windows as they are on screen, for the app tests that look at pixels or find controls.
#include <vector>
#include "app_test.h"

inline HWND app_window(const wchar_t* cls) {
    for (HWND w = nullptr; (w = FindWindowExW(nullptr, w, cls, nullptr));) {
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid == app_test::g_proc.dwProcessId) return w;
    }
    return nullptr;
}

// The settings window's pixels as they are on screen: read from the window, not drawn again as `screenshot` does.
inline std::vector<COLORREF> window_pixels(HWND wnd, int& w, int& h) {
    RECT rc;
    GetClientRect(wnd, &rc);
    w = rc.right, h = rc.bottom;
    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    HDC from = GetDC(wnd), dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(dc, bmp);
    BitBlt(dc, 0, 0, w, h, from, 0, 0, SRCCOPY);
    GdiFlush();
    std::vector<COLORREF> out((COLORREF*)bits, (COLORREF*)bits + (size_t)w * (size_t)h);
    SelectObject(dc, old);
    DeleteObject(bmp);
    DeleteDC(dc);
    ReleaseDC(wnd, from);
    return out;
}

// Waits until the app has painted what's pending. WM_NULL is answered between two messages, so never halfway a paint.
inline void finish_painting(HWND wnd) {
    for (int i = 0; i < 2; ++i) {
        SendMessageW(wnd, WM_NULL, 0, 0);
        RedrawWindow(wnd, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
    }
    SendMessageW(wnd, WM_NULL, 0, 0);
}
