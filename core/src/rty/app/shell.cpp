/// @file
/// Implementation of rty/app/shell.h.
/// @ingroup app
#include "rty/app/shell.h"
#include <dwmapi.h>

namespace rty::app {

static const DWORD DWMWA_DARK_MODE = 20;  ///< DWMWA_USE_IMMERSIVE_DARK_MODE; older MinGW headers lack the names
static const DWORD DWMWA_CORNERS = 33;    ///< DWMWA_WINDOW_CORNER_PREFERENCE (Windows 11)
static const DWORD DWMWA_BACKDROP = 38;   ///< DWMWA_SYSTEMBACKDROP_TYPE (Windows 11 22H2)
static const int CORNERS_ROUND = 2;       ///< DWMWCP_ROUND
static const int BACKDROP_MICA = 2;       ///< DWMSBT_MAINWINDOW
static const int NAV_ROW_HEIGHT = 40;     ///< a navigation row at 100 %
static const int NAV_SUB_INDENT = 28;     ///< how far a row under another is indented

bool high_contrast() {
    HIGHCONTRASTW hc{sizeof hc};
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
}

Palette palette(bool dark) {
    Palette p;
    if (high_contrast()) {  // the user's own colors, focus ring included (SPEC sections 4 and 6)
        p.high_contrast = true;
        p.bg = p.surface = p.field = GetSysColor(COLOR_WINDOW);
        p.text = p.muted = p.focus = GetSysColor(COLOR_WINDOWTEXT);
        p.accent = p.selected = GetSysColor(COLOR_HIGHLIGHT);
        p.dark = GetRValue(p.bg) + GetGValue(p.bg) + GetBValue(p.bg) < 3 * 128;
        return p;
    }
    p.dark = dark;
    p.bg = dark ? RGB(0x20, 0x20, 0x20) : RGB(0xf3, 0xf3, 0xf3);
    p.surface = dark ? RGB(0x2b, 0x2b, 0x2b) : RGB(0xfb, 0xfb, 0xfb);
    p.field = dark ? RGB(0x32, 0x32, 0x32) : RGB(0xff, 0xff, 0xff);
    p.text = dark ? RGB(0xff, 0xff, 0xff) : RGB(0x1a, 0x1a, 0x1a);
    p.muted = dark ? RGB(0xc5, 0xc5, 0xc5) : RGB(0x5d, 0x5d, 0x5d);
    p.accent = dark ? RGB(0x60, 0xcd, 0xff) : RGB(0x00, 0x5f, 0xb8);
    p.selected = dark ? RGB(0x2d, 0x2d, 0x2d) : RGB(0xea, 0xea, 0xea);
    p.focus = p.text;
    return p;
}

static int s_dpi = 0;  ///< the DPI px() scales to; 0 until first asked

void set_dpi(int dpi) { s_dpi = dpi; }

int px(int px) {
    if (!s_dpi) s_dpi = (int)GetDpiForSystem();
    return MulDiv(px, s_dpi, 96);
}

/// Whether a font family is installed.
/// @param face The family's name.
/// @return True if it is.
static bool installed(const wchar_t* face) {
    LOGFONTW query{};
    query.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(query.lfFaceName, face, LF_FACESIZE - 1);
    bool found = false;
    HDC dc = GetDC(nullptr);
    EnumFontFamiliesExW(
        dc, &query, [](const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM found) { return *(bool*)found = true, 0; },
        (LPARAM)&found, 0);
    ReleaseDC(nullptr, dc);
    return found;
}

/// A font at a size in pixels at 100 %.
/// @param face Its family.
/// @param size Its height in pixels at 100 %.
/// @param weight FW_NORMAL, FW_SEMIBOLD...
/// @return The font.
static HFONT font(const wchar_t* face, int size, int weight) {
    return CreateFontW(-px(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
}

Fonts::Fonts() {
    bool variable = installed(L"Segoe UI Variable Text");  // Windows 11
    text = font(variable ? L"Segoe UI Variable Text" : L"Segoe UI", 14, FW_NORMAL);
    title = font(variable ? L"Segoe UI Variable Display" : L"Segoe UI", 28, FW_SEMIBOLD);
    icons = font(installed(L"Segoe Fluent Icons") ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets", 16, FW_NORMAL);
}

Fonts::~Fonts() {
    DeleteObject(text);
    DeleteObject(title);
    DeleteObject(icons);
}

void style_frame(HWND wnd, const Palette& p) {
    BOOL dark = p.dark;
    DwmSetWindowAttribute(wnd, DWMWA_DARK_MODE, &dark, sizeof dark);
    // Both fail harmlessly before Windows 11: the frame stays flat.
    DwmSetWindowAttribute(wnd, DWMWA_CORNERS, &CORNERS_ROUND, sizeof CORNERS_ROUND);
    DwmSetWindowAttribute(wnd, DWMWA_BACKDROP, &BACKDROP_MICA, sizeof BACKDROP_MICA);
    // The title bar takes a theme change only when its frame is redrawn (otherwise at the next activation).
    SetWindowPos(wnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

HWND make_nav(HWND parent, HINSTANCE inst, const Fonts& fonts) {
    HWND nav = CreateWindowExW(
        0, L"LISTBOX", L"Navigation",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT, 0,
        0, 0, 0, parent, nullptr, inst, nullptr);
    SendMessageW(nav, WM_SETFONT, (WPARAM)fonts.text, FALSE);
    SendMessageW(nav, LB_SETITEMHEIGHT, 0, px(NAV_ROW_HEIGHT));
    return nav;
}

int text_width(HWND control, const std::wstring& text) {
    HDC dc = GetDC(control);
    HGDIOBJ old = SelectObject(dc, (HFONT)SendMessageW(control, WM_GETFONT, 0, 0));
    SIZE size{};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &size);
    SelectObject(dc, old);
    ReleaseDC(control, dc);
    return size.cx;
}

void draw_nav_item(const DRAWITEMSTRUCT& d, const Palette& p, const Fonts& fonts, wchar_t icon, bool sub) {
    if (d.itemID == (UINT)-1) return;
    HDC dc = d.hDC;
    RECT rc = d.rcItem;
    HBRUSH bg = CreateSolidBrush(p.bg);
    FillRect(dc, &rc, bg);
    DeleteObject(bg);
    RECT row = {rc.left + px(4), rc.top + px(2), rc.right - px(4), rc.bottom - px(2)};
    bool selected = d.itemState & ODS_SELECTED;
    if (selected) {
        HBRUSH b = CreateSolidBrush(p.selected);
        HPEN none = (HPEN)GetStockObject(NULL_PEN);
        HGDIOBJ old_b = SelectObject(dc, b), old_p = SelectObject(dc, none);
        RoundRect(dc, row.left, row.top, row.right + 1, row.bottom + 1, px(8), px(8));
        SelectObject(dc, old_b);
        SelectObject(dc, old_p);
        DeleteObject(b);
        RECT bar = {row.left, row.top + px(10), row.left + px(3), row.bottom - px(10)};  // the accent bar
        HBRUSH accent = CreateSolidBrush(p.accent);
        FillRect(dc, &bar, accent);
        DeleteObject(accent);
    }
    SetBkMode(dc, TRANSPARENT);
    // High contrast: the selected row is the highlight color, so its text is the highlight text color.
    SetTextColor(dc, p.high_contrast && selected ? GetSysColor(COLOR_HIGHLIGHTTEXT) : p.text);
    int x = row.left + px(12) + (sub ? px(NAV_SUB_INDENT) : 0);
    if (icon) {
        RECT ir = {x, row.top, x + px(20), row.bottom};
        HGDIOBJ old = SelectObject(dc, fonts.icons);
        DrawTextW(dc, &icon, 1, &ir, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
        SelectObject(dc, old);
    }
    wchar_t name[128] = L"";
    if (SendMessageW(d.hwndItem, LB_GETTEXTLEN, d.itemID, 0) < 128)
        SendMessageW(d.hwndItem, LB_GETTEXT, d.itemID, (LPARAM)name);
    RECT tr = {x + (icon ? px(32) : 0), row.top, row.right - px(8), row.bottom};
    HGDIOBJ old = SelectObject(dc, fonts.text);
    DrawTextW(dc, name, -1, &tr, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(dc, old);
    // 2 px ring, only while the window shows focus cues (after keyboard use)
    if ((d.itemState & ODS_FOCUS) && !(SendMessageW(d.hwndItem, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
        HPEN pen = CreatePen(PS_INSIDEFRAME, px(2), p.focus);
        HGDIOBJ old_p = SelectObject(dc, pen), old_b = SelectObject(dc, GetStockObject(NULL_BRUSH));
        RoundRect(dc, rc.left + px(2), rc.top, rc.right - px(2), rc.bottom, px(10),
                  px(10));  // around the row, not on its bar
        SelectObject(dc, old_p);
        SelectObject(dc, old_b);
        DeleteObject(pen);
    }
}

}  // namespace rty::app
