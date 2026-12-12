/// @file
/// Implementation of rty/app/debug_window.h.
/// @ingroup app
#include "rty/app/debug_window.h"
#include "rty/app/app_icon.h"
#include <uxtheme.h>
#include "rty/core/utf8.h"

namespace rty::app {

static const UINT WM_LOG_FLUSH = WM_APP + 2;  ///< new log lines are waiting in pending_
static const int LOG_TRIM_CHARS = 1'000'000;  ///< the Log page drops its oldest half past this size
static DebugWindow* s_instance = nullptr;     ///< the one window, for the logger's sink

DebugWindow::DebugWindow(HINSTANCE inst, const Fonts& fonts, const logging::Logger& parent)
    : log_("Debug", parent), fonts_(fonts) {
    WNDCLASSW wc{};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = wnd_proc;
    wc.lpszClassName = L"rty-debug";
    RegisterClassW(&wc);
    mono_font_ =
        CreateFontW(-px(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Consolas");
    wnd_ = CreateWindowExW(0, L"rty-debug", L"R-TP0 debug", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, px(1000),
                           px(700), nullptr, nullptr, inst, this);
    set_app_icon(wnd_);
    nav_ = make_nav(wnd_, inst, fonts_);
    SendMessageW(nav_, LB_ADDSTRING, 0, (LPARAM)L"Log");
    SendMessageW(nav_, LB_SETCURSEL, 0, 0);
    log_edit_ = CreateWindowExW(0, L"EDIT", L"",
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE |
                                    ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
                                0, 0, 0, 0, wnd_, nullptr, inst, nullptr);
    SendMessageW(log_edit_, WM_SETFONT, (WPARAM)mono_font_, FALSE);
    SendMessageW(log_edit_, EM_SETLIMITTEXT, 0, 0);  // 0: no 32 KB default limit
    set_palette(palette(false));
    layout();
    s_instance = this;
    logging::set_sink(sink);
}

DebugWindow::~DebugWindow() {
    logging::set_sink(nullptr);
    s_instance = nullptr;
    DestroyWindow(wnd_);
    DeleteObject(mono_font_);
    DeleteObject(bg_brush_);
}

void DebugWindow::set_palette(const Palette& p) {
    palette_ = p;
    DeleteObject(bg_brush_);
    bg_brush_ = CreateSolidBrush(p.bg);
    style_frame(wnd_, p);
    SetWindowTheme(log_edit_, p.dark ? L"DarkMode_Explorer" : nullptr, nullptr);  // scrollbars
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

void DebugWindow::layout() {
    RECT rc;
    GetClientRect(wnd_, &rc);
    int x = px(8) + nav_width() + px(16);
    MoveWindow(nav_, px(8), px(8), nav_width(), rc.bottom - px(16), TRUE);
    MoveWindow(log_edit_, x, px(72), rc.right - x - px(16), rc.bottom - px(88), TRUE);
}

void DebugWindow::set_visible(bool visible) {
    ShowWindow(wnd_, visible ? SW_SHOW : SW_HIDE);
    if (visible) SetForegroundWindow(wnd_);
}

/// Logger thread side: queue the line and wake the UI thread once per batch.
/// @param line The log line.
void DebugWindow::sink(const std::string& line) {
    DebugWindow* self = s_instance;
    if (!self) return;
    std::lock_guard<std::mutex> lock(self->pending_mutex_);
    if (self->pending_.empty()) PostMessageW(self->wnd_, WM_LOG_FLUSH, 0, 0);
    self->pending_ += line;
}

/// UI thread side: append the queued lines to the Log page.
void DebugWindow::flush_log() {
    std::string text;
    {
        std::lock_guard<std::mutex> lock(pending_mutex_);
        text.swap(pending_);
    }
    if (text.empty()) return;
    std::wstring w;
    for (wchar_t c : widen(text)) {
        if (c == L'\n') w += L'\r';  // the edit control needs \r\n
        w += c;
    }
    int len = GetWindowTextLengthW(log_edit_);
    if (len > LOG_TRIM_CHARS) {
        // shortcut: drops the oldest half, possibly mid-line; the full log is in run.log.
        SendMessageW(log_edit_, EM_SETSEL, 0, len / 2);
        SendMessageW(log_edit_, EM_REPLACESEL, FALSE, (LPARAM)L"");
        len = GetWindowTextLengthW(log_edit_);
    }
    SendMessageW(log_edit_, EM_SETSEL, len, len);
    SendMessageW(log_edit_, EM_REPLACESEL, FALSE, (LPARAM)w.c_str());
}

bool DebugWindow::log_contains(const std::string& text) {
    flush_log();  // IPC calls arrive as sent messages, ahead of the posted flush
    std::wstring all(GetWindowTextLengthW(log_edit_), L'\0');
    GetWindowTextW(log_edit_, all.data(), (int)all.size() + 1);
    return narrow(all).find(text) != std::string::npos;
}

LRESULT CALLBACK DebugWindow::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* self = (DebugWindow*)((CREATESTRUCTW*)lp)->lpCreateParams;
        self->wnd_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
    }
    auto* self = (DebugWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    return self ? self->handle(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT DebugWindow::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_LOG_FLUSH:
        flush_log();
        return 0;
    case WM_SIZE:
        if (nav_) layout();
        return 0;
    case WM_DRAWITEM:
        draw_nav_item(*(DRAWITEMSTRUCT*)lp, palette_, fonts_, 0, false);
        return TRUE;
    case WM_PAINT: {  // the page title
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(wnd_, &ps);
        RECT title = {px(8) + nav_width() + px(16), px(12), px(4000), px(64)};
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, palette_.text);
        HGDIOBJ old = SelectObject(dc, fonts_.title);
        DrawTextW(dc, L"Log", -1, &title, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        SelectObject(dc, old);
        EndPaint(wnd_, &ps);
        return 0;
    }
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORSTATIC:  // the read-only log
        SetTextColor((HDC)wp, palette_.text);
        SetBkColor((HDC)wp, palette_.bg);
        return (LRESULT)bg_brush_;
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(wnd_, &rc);
        FillRect((HDC)wp, &rc, bg_brush_);
        return 1;
    }
    case WM_CLOSE:
        set_visible(false);
        return 0;
    }
    return DefWindowProcW(wnd_, msg, wp, lp);
}

}  // namespace rty::app
