/// @file
/// Implementation of rty/app/shell.h.
/// @ingroup app
#include "rty/app/shell.h"
#include <algorithm>
#include <commctrl.h>
#include <dwmapi.h>
#include <oleacc.h>
#include <cstdlib>
#include <cstring>
#include "rty/core/presets.h"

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

/// A color token as a COLORREF.
/// @param theme The theme.
/// @param key The token.
/// @param base Built-in Light or Dark, if the theme's isn't valid.
/// @param problems If given, gets a line when it isn't valid.
/// @return The color.
static COLORREF token(const presets::Preset& theme, const char* key, const presets::Preset& base,
                      std::vector<std::string>* problems) {
    std::string v;
    color::Rgba c;
    if (theme.ini.get("window", key, v) && color::parse(v, c)) return RGB(c.r, c.g, c.b);
    if (problems) problems->push_back(std::string(key) + " \"" + v + "\" isn't a color");
    base.ini.get("window", key, v);
    color::parse(v, c);
    return RGB(c.r, c.g, c.b);
}

Palette palette(const presets::Preset& theme, std::vector<std::string>* problems) {
    Palette p;
    if (high_contrast()) {  // the user's own colors, focus ring included (SPEC sections 4 and 6)
        p.high_contrast = true;
        p.bg = p.surface = p.field = GetSysColor(COLOR_WINDOW);
        p.text = p.muted = p.focus = GetSysColor(COLOR_WINDOWTEXT);
        p.accent = p.selected = GetSysColor(COLOR_HIGHLIGHT);
        p.border = p.ok = p.warn = p.error = GetSysColor(COLOR_WINDOWTEXT);
        p.accent_text = GetSysColor(COLOR_HIGHLIGHTTEXT);
        p.dark = GetRValue(p.bg) + GetGValue(p.bg) + GetBValue(p.bg) < 3 * 128;
        return p;
    }
    std::string v;
    p.dark = theme.ini.get("theme", "dark", v) && v == "true";
    const auto& base = *presets::find(presets::builtin_themes(), p.dark ? "dark" : "light");
    p.bg = token(theme, "bg", base, problems);
    p.surface = token(theme, "surface", base, problems);
    p.field = token(theme, "surface-2", base, problems);
    p.text = token(theme, "text", base, problems);
    p.muted = token(theme, "muted", base, problems);
    p.accent = token(theme, "accent", base, problems);
    p.selected = token(theme, "selected", base, problems);
    p.focus = token(theme, "focus", base, problems);
    p.accent_text = token(theme, "accent-text", base, problems);
    p.ok = token(theme, "ok", base, problems);
    p.warn = token(theme, "warn", base, problems);
    p.error = token(theme, "error", base, problems);
    // Card and row lines: optional, so theme files from before it still load without a problem.
    color::Rgba line;
    p.border = theme.ini.get("window", "border", v) && color::parse(v, line)
                   ? RGB(line.r, line.g, line.b)
                   : (p.dark ? RGB(0x1d, 0x1d, 0x1d) : RGB(0xe5, 0xe5, 0xe5));
    char* end = nullptr;
    long r = theme.ini.get("window", "radius", v) ? std::strtol(v.c_str(), &end, 10) : -1;
    if (end && *end == 0 && r >= 0 && r <= 32)
        p.radius = (int)r;
    else if (problems)
        problems->push_back("radius \"" + v + "\" isn't 0..32");
    return p;
}

Palette palette(bool dark) { return palette(*presets::find(presets::builtin_themes(), dark ? "dark" : "light")); }

static int s_dpi = 0;  ///< the DPI px() scales to; 0 until first asked

void set_dpi(int dpi) { s_dpi = dpi; }

static bool s_win10 = false;  ///< `--compat win10`: the Windows 10 paths
static bool s_mica = false;   ///< the last style_frame() got Mica

void set_compat_win10(bool on) { s_win10 = on; }

bool frame_is_mica() { return s_mica; }

int px(int px) {
    if (!s_dpi) s_dpi = (int)GetDpiForSystem();
    return MulDiv(px, s_dpi, 96);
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
    // Picked by what's installed, not by the Windows version (SPEC §5b); --compat win10 takes the fallbacks.
    bool variable = !s_win10 && rty::presets::font_installed(L"Segoe UI Variable Text");  // Windows 11
    text_face = variable ? L"Segoe UI Variable Text" : L"Segoe UI";
    icon_face =
        !s_win10 && rty::presets::font_installed(L"Segoe Fluent Icons") ? L"Segoe Fluent Icons" : L"Segoe MDL2 Assets";
    text = font(text_face.c_str(), 14, FW_NORMAL);
    title = font(variable ? L"Segoe UI Variable Display" : L"Segoe UI", 28, FW_SEMIBOLD);
    icons = font(icon_face.c_str(), 16, FW_NORMAL);
    small = font(text_face.c_str(), 12, FW_NORMAL);
    heading = font(text_face.c_str(), 14, FW_SEMIBOLD);
}

Fonts::~Fonts() {
    DeleteObject(text);
    DeleteObject(title);
    DeleteObject(icons);
    DeleteObject(small);
    DeleteObject(heading);
}

/// Menus (the tray's) in the app's theme. Windows has no public way: uxtheme's SetPreferredAppMode (ordinal 135,
/// Windows 10 1903 and later) and FlushMenuThemes (136) are what other Win32 apps use. Where they're missing, menus
/// stay light.
/// @param dark The theme in use is dark.
static void style_menus(bool dark) {
    using SetMode = int(WINAPI*)(int);  // 2: always dark, 3: always light
    using Flush = void(WINAPI*)();
    static HMODULE ux = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    static auto set_mode = ux ? (SetMode)(void*)GetProcAddress(ux, MAKEINTRESOURCEA(135)) : nullptr;
    static auto flush = ux ? (Flush)(void*)GetProcAddress(ux, MAKEINTRESOURCEA(136)) : nullptr;
    // shortcut: on Windows 10 1809, 135 is AllowDarkModeForApp(BOOL), so menus follow Windows' mode, not the app's;
    // 1809 is out of support, check the build number if anyone still runs it.
    if (!set_mode || !flush) return;
    set_mode(dark ? 2 : 3);
    flush();
}

void style_frame(HWND wnd, const Palette& p) {
    BOOL dark = p.dark;
    DwmSetWindowAttribute(wnd, DWMWA_DARK_MODE, &dark, sizeof dark);
    style_menus(p.dark);
    // Both fail harmlessly before Windows 11: the frame stays flat.
    s_mica = !s_win10 && SUCCEEDED(DwmSetWindowAttribute(wnd, DWMWA_CORNERS, &CORNERS_ROUND, sizeof CORNERS_ROUND)) &&
             SUCCEEDED(DwmSetWindowAttribute(wnd, DWMWA_BACKDROP, &BACKDROP_MICA, sizeof BACKDROP_MICA));
    // The title bar takes a theme change only when its frame is redrawn (otherwise at the next activation).
    SetWindowPos(wnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    // An inactive window's caption keeps its old colors even so: drawn active and back, it takes the new ones.
    if (IsWindowVisible(wnd)) {
        BOOL active = GetForegroundWindow() == wnd;  // the real state last: never paint a background window active
        SendMessageW(wnd, WM_NCACTIVATE, !active, 0);
        SendMessageW(wnd, WM_NCACTIVATE, active, 0);
    }
}

void draw_and_commit(HDC screen, const RECT& area, const std::function<void(HDC)>& draw) {
    if (IsRectEmpty(&area)) return;
    HDC mem = CreateCompatibleDC(screen);
    // From 0,0, not from the area's corner: GDI+ ignores a DC's origin, so texts beside its shapes would move.
    HBITMAP bmp = CreateCompatibleBitmap(screen, area.right, area.bottom);
    if (!mem || !bmp) {  // no memory for it: straight to the screen
        draw(screen);
    } else {
        HGDIOBJ old = SelectObject(mem, bmp);
        draw(mem);
        BitBlt(screen, area.left, area.top, area.right - area.left, area.bottom - area.top, mem, area.left, area.top,
               SRCCOPY);
        SelectObject(mem, old);
    }
    if (bmp) DeleteObject(bmp);
    if (mem) DeleteDC(mem);
}

void commit_control(HWND control) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(control, &ps);
    RECT rc;
    GetClientRect(control, &rc);
    draw_and_commit(dc, rc,
                    [&](HDC mem) { SendMessageW(control, WM_PRINT, (WPARAM)mem, PRF_CLIENT | PRF_ERASEBKGND); });
    EndPaint(control, &ps);
}

/// A child's place in its parent.
/// @param parent The parent window.
/// @param child The child.
/// @return Its rectangle, from the parent's top left.
static RECT place_in(HWND parent, HWND child) {
    RECT at;
    GetWindowRect(child, &at);
    MapWindowPoints(nullptr, parent, (POINT*)&at, 2);
    return at;
}

void draw_window(HWND wnd, HDC mem, const std::function<void(HDC)>& paint, HDC screen, const std::vector<HWND>& keep) {
    RECT rc;
    GetClientRect(wnd, &rc);
    paint(mem);
    HWND first = GetWindow(wnd, GW_CHILD);
    for (HWND w = first ? GetWindow(first, GW_HWNDLAST) : nullptr; w; w = GetWindow(w, GW_HWNDPREV)) {
        RECT at = place_in(wnd, w), seen;
        if (!(GetWindowLongPtrW(w, GWL_STYLE) & WS_VISIBLE) || !IntersectRect(&seen, &at, &rc)) continue;
        const int width = at.right - at.left, height = at.bottom - at.top;
        if (std::find(keep.begin(), keep.end(), w) != keep.end()) {
            BitBlt(mem, at.left, at.top, width, height, screen, at.left, at.top, SRCCOPY);
            continue;
        }
        SetViewportOrgEx(mem, at.left, at.top, nullptr);  // where its picture goes
        draw_and_commit(mem, {0, 0, width, height}, [&](HDC own) {
            SendMessageW(w, WM_PRINT, (WPARAM)own, PRF_CLIENT | PRF_NONCLIENT | PRF_ERASEBKGND | PRF_CHILDREN);
        });
        SetViewportOrgEx(mem, 0, 0, nullptr);
    }
}

/// A text box with a hint (set_hint()): paints it while it's empty.
/// @wndproc
/// @param id The subclass's id.
/// @param ref The Palette.
static LRESULT CALLBACK hint_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    auto empty = [&] { return DefSubclassProc(hwnd, WM_GETTEXTLENGTH, 0, 0) == 0; };
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, hint_proc, id);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    const bool was_empty = empty();
    if (was_empty && msg == WM_ERASEBKGND) return 1;
    if (was_empty && msg == WM_PAINT) {
        commit_control(hwnd);
        return 0;
    }
    if (was_empty && msg == WM_PRINTCLIENT) {
        const Palette& p = *(const Palette*)ref;
        HDC dc = (HDC)wp;
        wchar_t hint[128] = L"";
        DefSubclassProc(hwnd, EM_GETCUEBANNER, (WPARAM)hint, (LPARAM)std::size(hint));
        RECT all, text;
        GetClientRect(hwnd, &all);
        DefSubclassProc(hwnd, EM_GETRECT, 0, (LPARAM)&text);  // where the typed text goes
        HBRUSH field = CreateSolidBrush(p.field);
        FillRect(dc, &all, field);
        DeleteObject(field);
        HGDIOBJ old = SelectObject(dc, (HFONT)DefSubclassProc(hwnd, WM_GETFONT, 0, 0));
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, p.muted);
        DrawTextW(dc, hint, -1, &text, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        SelectObject(dc, old);
        return 0;
    }
    LRESULT out = DefSubclassProc(hwnd, msg, wp, lp);
    // The text box draws some changes straight to the screen, with Windows' hint or (after a click) none: ours goes
    // over it.
    if (empty() != was_empty || (was_empty && (msg == WM_SETFOCUS || msg == WM_KILLFOCUS || msg == WM_LBUTTONDOWN ||
                                               msg == WM_LBUTTONDBLCLK || msg == WM_LBUTTONUP)))
        InvalidateRect(hwnd, nullptr, TRUE);
    return out;
}

void set_hint(HWND edit, const std::wstring& hint, const Palette& palette) {
    SendMessageW(edit, EM_SETCUEBANNER, TRUE, (LPARAM)hint.c_str());  // TRUE: shown while focused too
    SetWindowSubclass(edit, hint_proc, 0, (DWORD_PTR)&palette);
}

void commit_window(HWND wnd, const std::function<void(HDC)>& paint, const std::vector<HWND>& keep) {
    RECT rc;
    GetClientRect(wnd, &rc);
    if (IsRectEmpty(&rc)) return;
    // Over the children; Find's list stays on top of a page.
    auto get_dc = [&] { return GetDCEx(wnd, nullptr, DCX_CACHE | DCX_CLIPSIBLINGS); };
    HideCaret(nullptr);  // a text box's caret isn't in the picture
    HDC dc = get_dc(), mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    bool whole = false;
    if (mem && bmp) {
        HGDIOBJ old = SelectObject(mem, bmp);
        draw_window(wnd, mem, paint, dc, keep);
        // Windows resets a DC in use when any window on the desktop shows or moves, and then cuts the children out:
        // a fresh DC for the commit, and another one if it happened even so.
        for (int tries = 0; tries < 5 && !whole; ++tries) {
            ReleaseDC(wnd, dc);
            dc = get_dc();
            BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
            RECT clip;
            whole = GetClipBox(dc, &clip) != COMPLEXREGION;
        }
        SelectObject(mem, old);
    }
    ReleaseDC(wnd, dc);
    if (bmp) DeleteObject(bmp);
    if (mem) DeleteDC(mem);
    ShowCaret(nullptr);
    if (!whole) {  // or no memory for it: each paints itself
        RedrawWindow(wnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN);
        return;
    }
    // What's on the screen now needn't paint again.
    RedrawWindow(wnd, nullptr, nullptr, RDW_VALIDATE | RDW_NOCHILDREN);
    for (HWND w = GetWindow(wnd, GW_CHILD); w; w = GetWindow(w, GW_HWNDNEXT))
        if (std::find(keep.begin(), keep.end(), w) == keep.end())
            RedrawWindow(w, nullptr, nullptr, RDW_VALIDATE | RDW_NOFRAME | RDW_ALLCHILDREN);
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
        RoundRect(dc, row.left, row.top, row.right + 1, row.bottom + 1, px(p.radius), px(p.radius));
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
    if ((d.itemState & ODS_FOCUS) && focus_cues(d.hwndItem)) {
        HPEN pen = CreatePen(PS_INSIDEFRAME, px(2), p.focus);
        HGDIOBJ old_p = SelectObject(dc, pen), old_b = SelectObject(dc, GetStockObject(NULL_BRUSH));
        RoundRect(dc, rc.left + px(2), rc.top, rc.right - px(2), rc.bottom, px(10),
                  px(10));  // around the row, not on its bar
        SelectObject(dc, old_p);
        SelectObject(dc, old_b);
        DeleteObject(pen);
    }
}

bool enter_presses(const MSG& msg) {
    if (msg.message != WM_KEYDOWN || msg.wParam != VK_RETURN) return false;
    wchar_t cls[16] = L"";
    GetClassNameW(msg.hwnd, cls, 16);
    const LONG_PTR type = GetWindowLongPtrW(msg.hwnd, GWL_STYLE) & BS_TYPEMASK;
    if (lstrcmpiW(cls, L"BUTTON") != 0 || (type != BS_PUSHBUTTON && type != BS_DEFPUSHBUTTON && type != BS_OWNERDRAW))
        return false;               // a check box or a radio button: Enter isn't theirs
    if (!(msg.lParam & (1 << 30)))  // not a repeat
        SendMessageW(GetParent(msg.hwnd), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(msg.hwnd), BN_CLICKED), (LPARAM)msg.hwnd);
    return true;
}

bool copy_to_clipboard(HWND owner, const std::wstring& text) {
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    bool ok = false;
    if (HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t))) {
        memcpy(GlobalLock(mem), text.c_str(), (text.size() + 1) * sizeof(wchar_t));
        GlobalUnlock(mem);
        ok = SetClipboardData(CF_UNICODETEXT, mem) != nullptr;
        if (!ok) GlobalFree(mem);
    }
    CloseClipboard();
    return ok;
}

void announce(HWND control) {
    // The GUIDs from oleacc.h and uiautomationcoreapi.h, here so no TU has to define them with initguid.h.
    static const GUID clsid_props = {0xb5f8350b, 0x0548, 0x48b1, {0xa6, 0xee, 0x88, 0xbd, 0x00, 0xb4, 0xa5, 0xe7}};
    static const GUID iid_props = {0x6e26e776, 0x04f0, 0x495d, {0x80, 0xe4, 0x33, 0x30, 0x35, 0x2e, 0x31, 0x69}};
    static const GUID live_setting = {0xc12bcd8e, 0x2a8e, 0x4950, {0x8a, 0xe7, 0x36, 0x25, 0x11, 0x1d, 0x58, 0xeb}};
    HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    IAccPropServices* props = nullptr;
    if (SUCCEEDED(CoCreateInstance(clsid_props, nullptr, CLSCTX_INPROC_SERVER, iid_props, (void**)&props))) {
        VARIANT polite{};  // zeroed: VariantInit() would need oleaut32
        polite.vt = VT_I4;
        polite.lVal = 1;  // LiveSetting Polite: read when the reader is free, the focus stays
        props->SetHwndProp(control, (DWORD)OBJID_CLIENT, CHILDID_SELF, live_setting, polite);
        props->Release();
    }
    if (SUCCEEDED(com)) CoUninitialize();
    NotifyWinEvent(EVENT_OBJECT_LIVEREGIONCHANGED, control, OBJID_CLIENT, CHILDID_SELF);
}

}  // namespace rty::app
