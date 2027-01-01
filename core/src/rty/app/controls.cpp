/// @file
/// Implementation of rty/app/controls.h.
/// @ingroup app
#include "rty/app/controls.h"
#include <cwctype>
#include <algorithm>
#include <memory>
#include <tuple>
#include <commctrl.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include "rty/core/hotkey.h"
#include "rty/core/utf8.h"

namespace rty::app {

static const int PAD = 16;             ///< inside a card, left and right of a row; between controls
static const int GROUP_GAP = 24;       ///< before a group's heading
static const int HEADING = 28;         ///< a heading's height
static const int ROW_MIN = 52;         ///< a row without description
static const int ROW_MIN_DESC = 68;    ///< a row with one
static const int NEST = 52;            ///< a nested row's indent
static const int CONTROL_H = 32;       ///< a control's height
static const int TOGGLE_W = 96;        ///< "Off" and the switch
static const int SLIDER_W = 180;       ///< a slider's track
static const int SLIDER_VALUE_W = 64;  ///< its value at the right
static const int DROPDOWN_MIN = 220;   ///< SPEC section 2
static const int RIGHT_GAP = 24;       ///< between the card and the page's scroll bar
static const int CARD_MIN_W = 140;     ///< add_cards(): a card's least width
static const int CARD_H = 104;         ///< a card's height: 10 + its 56 px sample + 8 + its name (20) + 10
static const int CARD_GAP = 8;         ///< between cards
static const int ITEM_H = 36;          ///< a drop-down list's item
static const int LIST_ROWS = 10;       ///< a drop-down list's items shown before it scrolls

/// A GDI+ color from a COLORREF.
/// @param c The color.
/// @return It, opaque.
static Gdiplus::Color gp(COLORREF c) { return Gdiplus::Color(255, GetRValue(c), GetGValue(c), GetBValue(c)); }

/// Two colors mixed.
/// @param a The first.
/// @param b The second.
/// @param pct How much of a, in percent.
/// @return The mix.
static COLORREF mix(COLORREF a, COLORREF b, int pct) {
    return RGB((GetRValue(a) * pct + GetRValue(b) * (100 - pct)) / 100,
               (GetGValue(a) * pct + GetGValue(b) * (100 - pct)) / 100,
               (GetBValue(a) * pct + GetBValue(b) * (100 - pct)) / 100);
}

/// A rounded rectangle's path.
/// @param r The rectangle.
/// @param radius Its corners' radius.
/// @param path Filled with it.
static void rounded(const Gdiplus::RectF& r, float radius, Gdiplus::GraphicsPath& path) {
    float d = radius * 2;
    path.AddArc(r.X, r.Y, d, d, 180, 90);
    path.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
    path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
    path.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
    path.CloseFigure();
}

/// How tall a text is when wrapped to a width.
/// @param dc A screen DC.
/// @param font Its font.
/// @param text The text.
/// @param width The width.
/// @return The height.
static int wrapped_height(HDC dc, HFONT font, const std::wstring& text, int width) {
    HGDIOBJ old = SelectObject(dc, font);
    RECT r = {0, 0, std::max(width, 1), 0};
    DrawTextW(dc, text.c_str(), -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    SelectObject(dc, old);
    return r.bottom;
}

Page::Page(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette) : inst_(inst), fonts_(fonts) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = wnd_proc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"rty-page";
        RegisterClassW(&wc);
        registered = true;
    }
    wnd_ = CreateWindowExW(WS_EX_CONTROLPARENT, L"rty-page", L"", WS_CHILD | WS_VSCROLL | WS_CLIPCHILDREN, 0, 0, 0, 0,
                           parent, nullptr, inst, this);
    tooltip_ = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0,
                               0, 0, wnd_, nullptr, inst, nullptr);
    SendMessageW(tooltip_, TTM_SETMAXTIPWIDTH, 0, 600);
    chevron_ = CreateFontW(-px(12), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                           fonts.icon_face.c_str());
    set_palette(palette);
}

Page::~Page() {
    DestroyWindow(tooltip_);  // a popup: not destroyed with the page
    DestroyWindow(wnd_);
    DeleteObject(bg_);
    DeleteObject(surface_);
    DeleteObject(field_);
    if (info_brush_) DeleteObject(info_brush_);
    DeleteObject(chevron_);
}

void Page::set_palette(const Palette& palette) {
    palette_ = palette;
    DeleteObject(bg_);
    DeleteObject(surface_);
    DeleteObject(field_);
    bg_ = CreateSolidBrush(palette.bg);
    surface_ = CreateSolidBrush(palette.surface);
    field_ = CreateSolidBrush(palette.field);
    // Windows' own dark variants of the control styles; nullptr puts back the default.
    const wchar_t* explorer = palette.dark ? L"DarkMode_Explorer" : nullptr;
    const wchar_t* cfd = palette.dark ? L"DarkMode_CFD" : nullptr;
    SetWindowTheme(wnd_, explorer, nullptr);  // the scroll bar
    for (auto& r : rows_)
        for (auto& c : r.controls) {
            SetWindowTheme(c.wnd, c.kind == "edit" || c.kind == "number" ? cfd : explorer, nullptr);
            COMBOBOXINFO info{sizeof info};  // drop-downs are drawn in the palette; their list's scroll bar isn't
            if (c.kind == "dropdown" && GetComboBoxInfo(c.wnd, &info)) SetWindowTheme(info.hwndList, explorer, nullptr);
        }
    redraw_all();
}

HWND Page::make(const wchar_t* cls, const std::wstring& text, DWORD style, DWORD ex) {
    HWND h = CreateWindowExW(ex, cls, text.c_str(), WS_CHILD | style, 0, 0, 0, 0, wnd_, nullptr, inst_, nullptr);
    // Text boxes and drop-downs have their own ways of painting.
    if (wcscmp(cls, L"EDIT") != 0 && wcscmp(cls, WC_COMBOBOXW) != 0)
        SetWindowSubclass(h, control_proc, 2, (DWORD_PTR)this);
    SendMessageW(h, WM_SETFONT, (WPARAM)fonts_.text, FALSE);
    return h;
}

void Page::group(const std::wstring& heading, bool advanced, bool bare) {
    groups_.push_back({heading, advanced, bare});
}

Page::RowId Page::row(const std::wstring& label, const std::wstring& description, RowId parent, wchar_t icon) {
    if (groups_.empty()) group(L"");
    Row r;
    r.group = (int)groups_.size() - 1;
    r.parent = parent;
    if (icon) {
        r.icon = make(L"STATIC", std::wstring(1, icon), SS_CENTER | SS_CENTERIMAGE | SS_NOPREFIX);
        SendMessageW(r.icon, WM_SETFONT, (WPARAM)fonts_.icons, FALSE);
    }
    // A label's static comes right before its controls, so screen readers name them by it (add() moves the
    // description after them).
    r.label = make(L"STATIC", label, SS_LEFT | SS_NOPREFIX);
    if (!description.empty()) {
        r.description = make(L"STATIC", description, SS_LEFT | SS_NOPREFIX);
        SendMessageW(r.description, WM_SETFONT, (WPARAM)fonts_.small, FALSE);
    }
    rows_.push_back(r);
    return (RowId)rows_.size() - 1;
}

void Page::set_label(RowId row, const std::wstring& text) {
    if (text_of(rows_[row].label) == text) return;
    SetWindowTextW(rows_[row].label, text.c_str());
    arrange();
}

void Page::show_row(RowId row, bool shown) {
    if (rows_[row].hidden == !shown) return;
    rows_[row].hidden = !shown;
    arrange();
}

void Page::set_greyed(HWND control, bool greyed) {
    Control* c = find(control);
    if (!c || c->greyed == greyed) return;
    c->greyed = greyed;
    if (c->kind == "edit" || c->kind == "number") {
        SendMessageW(control, EM_SETREADONLY, greyed, 0);
        LONG style = GetWindowLongW(control, GWL_STYLE);
        SetWindowLongW(control, GWL_STYLE, greyed ? style & ~WS_TABSTOP : style | WS_TABSTOP);
    } else {
        EnableWindow(control, !greyed);
    }
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);  // its label and unit too
}

void Page::to_left(HWND control) {
    if (Control* c = find(control)) c->left = true;
}

void Page::set_description(RowId row, const std::wstring& text) {
    Row& r = rows_[row];
    if (!r.description && text.empty()) return;
    if (!r.description) {
        r.description = make(L"STATIC", text, SS_LEFT | SS_NOPREFIX);
        SendMessageW(r.description, WM_SETFONT, (WPARAM)fonts_.small, FALSE);
    } else if (text_of(r.description) == text) {
        return;  // unchanged: no layout (a live description may be set often)
    } else if (text.empty()) {
        DestroyWindow(r.description);
        r.description = nullptr;
    } else {
        SetWindowTextW(r.description, text.c_str());
    }
    arrange();  // it may wrap to more or fewer lines
}

HWND Page::add(RowId row, Control c) {
    HWND h = c.wnd;
    // A text box or drop-down is named for screen readers by the static just before it: the label, not the
    // description, which row() made between them.
    if (HWND d = rows_[row].description) SetWindowPos(d, h, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    rows_[row].controls.push_back(std::move(c));
    return h;
}

HWND Page::add_toggle(RowId row, bool on, std::function<void(bool)> changed) {
    // A check box, custom-drawn as a switch: screen readers still read it as one that's checked or not.
    Control c;
    c.wnd = make(L"BUTTON", text_of(rows_[row].label), WS_TABSTOP | BS_AUTOCHECKBOX);
    SendMessageW(c.wnd, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
    c.width = px(TOGGLE_W);
    c.kind = "toggle";
    c.toggled = std::move(changed);
    return add(row, std::move(c));
}

/// Where the mouse was last, on the screen, for the one list that can be open.
static POINT g_list_mouse;

/// A drop-down's list: Windows says the mouse moved when the list opens or scrolls under it, and the item there would
/// take the highlight. Only a mouse that did move gets through.
/// @wndproc
static LRESULT CALLBACK only_a_moving_mouse(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, only_a_moving_mouse, 1);
    if (msg == WM_MOUSEMOVE) {
        POINT at = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        ClientToScreen(hwnd, &at);
        if (at.x == g_list_mouse.x && at.y == g_list_mouse.y) return 0;
        g_list_mouse = at;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

HWND Page::add_dropdown(RowId row, const std::vector<std::wstring>& items, int selected,
                        std::function<void(int)> changed) {
    Control c;
    // Still Windows' combo box (its keys, its name for screen readers), drawn by us: the box in dropdown_proc, the
    // list's items in WM_DRAWITEM. CBS_HASSTRINGS keeps the items readable (screen readers, CB_GETLBTEXT).
    c.wnd = make(WC_COMBOBOXW, L"", WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS);
    for (auto& item : items) SendMessageW(c.wnd, CB_ADDSTRING, 0, (LPARAM)item.c_str());
    SendMessageW(c.wnd, CB_SETCURSEL, (WPARAM)selected, 0);
    SendMessageW(c.wnd, CB_SETMINVISIBLE, LIST_ROWS, 0);
    // The box is its field's item height plus its frame: make the whole of it CONTROL_H.
    RECT wr;
    GetWindowRect(c.wnd, &wr);
    int field = (int)SendMessageW(c.wnd, CB_GETITEMHEIGHT, (WPARAM)-1, 0);
    SendMessageW(c.wnd, CB_SETITEMHEIGHT, (WPARAM)-1, field + px(CONTROL_H) - (wr.bottom - wr.top));
    COMBOBOXINFO info{sizeof info};
    if (GetComboBoxInfo(c.wnd, &info)) {
        if (palette_.dark) SetWindowTheme(info.hwndList, L"DarkMode_Explorer", nullptr);  // a dark scroll bar
        DWORD round_small = 3;  // DWMWCP_ROUNDSMALL: Windows 11's small corners; Windows 10 stays square
        if (frame_is_mica())    // DWMWA_WINDOW_CORNER_PREFERENCE
            DwmSetWindowAttribute(info.hwndList, 33, &round_small, sizeof round_small);
        SetWindowSubclass(info.hwndList, only_a_moving_mouse, 1, 0);
    }
    if (palette_.dark) SetWindowTheme(c.wnd, L"DarkMode_Explorer", nullptr);
    SetWindowSubclass(c.wnd, dropdown_proc, 0, (DWORD_PTR)this);
    c.kind = "dropdown";
    c.picked = std::move(changed);
    HWND h = add(row, std::move(c));
    fit_dropdown(h);
    return h;
}

void Page::fit_dropdown(HWND dropdown) {
    Control* c = find(dropdown);
    if (!c) return;
    int widest = 0, n = (int)SendMessageW(dropdown, CB_GETCOUNT, 0, 0);
    for (int i = 0; i < n; ++i) {
        std::wstring item(SendMessageW(dropdown, CB_GETLBTEXTLEN, i, 0), L'\0');
        SendMessageW(dropdown, CB_GETLBTEXT, i, (LPARAM)item.data());
        widest = std::max(widest, text_width(dropdown, item));
    }
    widest += px(48);  // the padding and the arrow
    c->width = std::max(px(DROPDOWN_MIN), widest);
    SendMessageW(dropdown, CB_SETDROPPEDWIDTH, widest + GetSystemMetrics(SM_CXVSCROLL), 0);
}

HWND Page::add_slider(RowId row, int min, int max, int value, std::function<std::wstring(int)> text,
                      std::function<void(int)> changed) {
    Control c;
    c.wnd = make(TRACKBAR_CLASSW, text_of(rows_[row].label), WS_TABSTOP | TBS_NOTICKS | TBS_HORZ);
    SendMessageW(c.wnd, TBM_SETRANGEMIN, FALSE, min);
    SendMessageW(c.wnd, TBM_SETRANGEMAX, FALSE, max);
    SendMessageW(c.wnd, TBM_SETPAGESIZE, 0, std::max(1, (max - min) / 10));
    SendMessageW(c.wnd, TBM_SETPOS, TRUE, value);
    c.value = make(L"STATIC", text(value), SS_RIGHT | SS_NOPREFIX | SS_CENTERIMAGE);
    c.width = px(SLIDER_W);
    c.kind = "slider";
    c.text = std::move(text);
    c.picked = std::move(changed);
    return add(row, std::move(c));
}

LRESULT CALLBACK Page::control_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    switch (msg) {
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, control_proc, id);
        break;
    case WM_MOUSEWHEEL:  // a slider would move: the page scrolls instead
        return SendMessageW(((Page*)ref)->wnd_, msg, wp, lp);
    case WM_SETFOCUS:
    case WM_KILLFOCUS:  // a link's focus ring is around its whole row, which the page draws
        if (const Row* r = ((Page*)ref)->link_row(hwnd)) {
            RECT ring = ((Page*)ref)->ring_rect(*r);
            InvalidateRect(((Page*)ref)->wnd_, &ring, TRUE);
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        InvalidateRect(hwnd, nullptr, FALSE);  // all of it: a slider invalidates only its own, smaller thumb
        commit_control(hwnd);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

std::wstring Page::text_of(HWND wnd) {
    std::wstring s(GetWindowTextLengthW(wnd), L'\0');
    GetWindowTextW(wnd, s.data(), (int)s.size() + 1);
    return s;
}

void Page::set_on(HWND control, bool on) {
    SendMessageW(control, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
    InvalidateRect(control, nullptr, TRUE);
}

bool Page::set_items(HWND dropdown, const std::vector<std::wstring>& items) {
    bool same = (size_t)SendMessageW(dropdown, CB_GETCOUNT, 0, 0) == items.size();
    for (size_t i = 0; same && i < items.size(); ++i) {
        std::wstring item(SendMessageW(dropdown, CB_GETLBTEXTLEN, i, 0), L'\0');
        SendMessageW(dropdown, CB_GETLBTEXT, i, (LPARAM)item.data());
        same = item == items[i];
    }
    if (same) return false;
    SendMessageW(dropdown, CB_RESETCONTENT, 0, 0);
    for (auto& item : items) SendMessageW(dropdown, CB_ADDSTRING, 0, (LPARAM)item.c_str());
    fit_dropdown(dropdown);
    return true;
}

void Page::select(HWND dropdown, int at) { SendMessageW(dropdown, CB_SETCURSEL, (WPARAM)at, 0); }

void Page::set_value(HWND slider, int value) {
    SendMessageW(slider, TBM_SETPOS, TRUE, value);
    slider_moved(slider);
}

void Page::set_text(HWND control, const std::wstring& text) { SetWindowTextW(control, text.c_str()); }

void Page::redraw(HWND control) { InvalidateRect(control, nullptr, TRUE); }

void Page::click(HWND control) { SendMessageW(wnd_, WM_COMMAND, MAKEWPARAM(0, BN_CLICKED), (LPARAM)control); }

const Page::Row* Page::link_row(HWND control) const {
    for (auto& r : rows_)
        for (auto& c : r.controls)
            if (c.wnd == control && c.kind == "link") return &r;
    return nullptr;
}

RECT Page::ring_rect(const Row& r) const {
    RECT ring = r.rect;
    OffsetRect(&ring, 0, -scroll_);
    return ring;
}

void Page::slider_moved(HWND slider) {
    if (Control* c = find(slider))
        SetWindowTextW(c->value, c->text((int)SendMessageW(slider, TBM_GETPOS, 0, 0)).c_str());
}

HWND Page::add_edit(RowId row, int width, bool number, const std::wstring& text,
                    std::function<void(const std::wstring&)> changed, int lines, const std::wstring& placeholder) {
    Control c;
    if (lines > 1) {  // across the card, under the label; Enter makes a new line
        c.wnd = make(L"EDIT", text, WS_TABSTOP | ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL);
        SetWindowSubclass(c.wnd, area_proc, 1, (DWORD_PTR)this);
    } else {
        c.wnd = make(L"EDIT", text, WS_TABSTOP | ES_AUTOHSCROLL | (number ? ES_NUMBER : 0));
        if (!placeholder.empty()) set_hint(c.wnd, placeholder, palette_);
    }
    SendMessageW(c.wnd, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);  // the field around it pads it
    c.width = px(width);
    c.kind = lines > 1 ? "area" : number ? "number" : "edit";
    c.lines = std::max(lines, 1);
    c.placeholder = placeholder;
    c.typed = std::move(changed);
    return add(row, std::move(c));
}

void Page::on_leave(HWND edit, std::function<void()> left) {
    if (Control* c = find(edit)) c->leave = std::move(left);
}

LRESULT CALLBACK Page::area_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR ref) {
    const bool empty = (msg == WM_PAINT || msg == WM_PRINTCLIENT) && GetWindowTextLengthW(hwnd) == 0;
    if (msg == WM_PAINT && empty) {  // with the placeholder, below
        commit_control(hwnd);
        return 0;
    }
    LRESULT out = DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, area_proc, 1);
    if (msg == WM_GETDLGCODE) out &= ~DLGC_WANTTAB;  // Tab moves on, as in a dialog; Enter makes a new line
    // The placeholder comes and goes with the text: the edit itself would redraw only the line it changed.
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS || msg == WM_CHAR || msg == WM_SETTEXT || msg == WM_PASTE ||
        msg == WM_CUT || msg == WM_CLEAR || msg == WM_UNDO || msg == EM_REPLACESEL ||
        (msg == WM_KEYDOWN && (wp == VK_DELETE || wp == VK_BACK)))
        InvalidateRect(hwnd, nullptr, TRUE);
    if (empty) {  // also while focused: a dialog starts there
        Page* page = (Page*)ref;
        const Control* c = page->find(hwnd);
        if (c && !c->placeholder.empty()) {
            HDC dc = (HDC)wp;
            RECT r;
            GetClientRect(hwnd, &r);
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, page->palette_.muted);
            HGDIOBJ old = SelectObject(dc, page->fonts_.text);
            DrawTextW(dc, c->placeholder.c_str(), -1, &r, DT_WORDBREAK | DT_NOPREFIX);
            SelectObject(dc, old);
        }
    }
    return out;
}

HWND Page::add_text(RowId row, const std::wstring& text, int width, bool path) {
    Control c;
    c.wnd = make(L"STATIC", text, SS_LEFT | SS_NOPREFIX | SS_CENTERIMAGE | (path ? SS_PATHELLIPSIS | SS_NOTIFY : 0));
    c.width = width ? px(width) : text_width(c.wnd, text) + px(4);
    c.kind = path ? "path" : "text";
    if (path) {  // the whole path, for when it's shortened
        TTTOOLINFOW ti{sizeof ti, TTF_IDISHWND | TTF_SUBCLASS, wnd_, (UINT_PTR)c.wnd};
        ti.lpszText = LPSTR_TEXTCALLBACKW;
        SendMessageW(tooltip_, TTM_ADDTOOLW, 0, (LPARAM)&ti);
    }
    return add(row, std::move(c));
}

HWND Page::add_button(RowId row, const std::wstring& text, std::function<void()> clicked, bool accent, bool external) {
    Control c;
    c.wnd = make(L"BUTTON", text, WS_TABSTOP | BS_PUSHBUTTON);
    c.width = std::max(px(96), text_width(c.wnd, text) + px(external ? 54 : 32));
    c.kind = accent ? "accent" : "button";
    c.external = external;
    c.clicked = std::move(clicked);
    return add(row, std::move(c));
}

void Page::set_read_only(HWND edit) {
    SendMessageW(edit, EM_SETREADONLY, TRUE, 0);
    SetWindowLongPtrW(edit, GWL_STYLE, GetWindowLongPtrW(edit, GWL_STYLE) | WS_VSCROLL);
    SetWindowPos(edit, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

bool Page::is_open(HWND expander) const {
    for (auto& r : rows_)
        for (auto& c : r.controls)
            if (c.wnd == expander) return c.open;
    return false;
}

HWND Page::add_expander(RowId row, bool open) {
    Control c;
    // Its name says whether it's open, for screen readers: "What's sent with it, closed".
    c.wnd = make(L"BUTTON", text_of(rows_[row].label) + (open ? L", open" : L", closed"), WS_TABSTOP | BS_PUSHBUTTON);
    c.width = px(20);
    c.kind = "expander";
    c.open = open;
    return add(row, std::move(c));
}

HWND Page::add_drawn(RowId row, int width, const std::wstring& name,
                     std::function<void(HDC, const RECT&, const Palette&)> paint) {
    Control c;
    c.wnd = make(L"STATIC", name, SS_OWNERDRAW);
    c.width = px(width);
    c.kind = "drawn";
    c.paint = std::move(paint);
    return add(row, std::move(c));
}

std::wstring advanced_text(const std::vector<std::wstring>& names) {
    const std::wstring general = L"Technical settings most people never need to change";
    std::wstring text;
    for (size_t i = 0; i < names.size() && i < 3; ++i) {
        std::wstring n = names[i];
        if (i == 2 && names.size() > 3) {
            text += L", and more";
            break;
        }
        if (i > 0 && n.size() > 1 && iswupper(n[0]) && iswlower(n[1])) n[0] = towlower(n[0]);  // not "VAD"
        text += (i ? L", " : L"") + n;
    }
    return text.empty() || text.size() > 70 ? general : text;
}

HWND Page::add_pill(RowId row, const std::wstring& text, bool badge) {
    HWND wnd = add_drawn(row, 0, text, [this, text, badge](HDC dc, const RECT& r, const Palette& p) {
        int h = px(22), y = (r.top + r.bottom - h) / 2;
        HBRUSH fill = CreateSolidBrush(badge ? mix(p.accent, p.surface, 15) : p.field);  // a badge: the accent, tinted
        HGDIOBJ ob = SelectObject(dc, fill), op = SelectObject(dc, GetStockObject(NULL_PEN));
        RoundRect(dc, r.left, y, r.right, y + h, h, h);
        SelectObject(dc, ob);
        SelectObject(dc, op);
        DeleteObject(fill);
        RECT t{r.left, y, r.right, y + h};
        HGDIOBJ of = SelectObject(dc, fonts_.small);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, badge ? p.accent : p.text);
        DrawTextW(dc, text.c_str(), -1, &t, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, of);
    });
    if (Control* c = find(wnd)) {  // as wide as its text in the small font, and some room each side
        if (badge) c->kind = "badge";
        HDC dc = GetDC(wnd);
        HGDIOBJ of = SelectObject(dc, fonts_.small);
        SIZE size{};
        GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &size);
        SelectObject(dc, of);
        ReleaseDC(wnd, dc);
        c->width = size.cx + px(20);
    }
    arrange();
    return wnd;
}

HWND Page::add_radio(RowId row, bool selected, std::function<void()> chosen) {
    // A radio button custom-drawn as a circle: screen readers read it as one of a set, named by the row's label.
    bool first = true;  // the set's first starts a group: arrow keys move inside it
    for (auto& r : rows_)
        for (auto& c : r.controls) first &= !(c.kind == "radio" && r.group == rows_[row].group);
    Control c;
    c.wnd = make(L"BUTTON", text_of(rows_[row].label), WS_TABSTOP | BS_RADIOBUTTON | (first ? WS_GROUP : 0));
    SendMessageW(c.wnd, BM_SETCHECK, selected ? BST_CHECKED : BST_UNCHECKED, 0);
    c.width = px(20);
    c.kind = "radio";
    c.clicked = std::move(chosen);
    return add(row, std::move(c));
}

void Page::set_radio(HWND radio) {
    int group = -1;
    for (auto& r : rows_)
        for (auto& c : r.controls)
            if (c.wnd == radio) group = r.group;
    for (auto& r : rows_)
        for (auto& c : r.controls)
            if ((c.kind == "radio" || c.kind == "card") && r.group == group) {
                SendMessageW(c.wnd, BM_SETCHECK, c.wnd == radio ? BST_CHECKED : BST_UNCHECKED, 0);
                InvalidateRect(c.wnd, nullptr, TRUE);
            }
}

HWND Page::add_link(RowId row, std::function<void()> opened, bool external) {
    Control c;
    c.wnd = make(L"BUTTON", text_of(rows_[row].label), WS_TABSTOP | BS_PUSHBUTTON);
    c.width = px(32);
    c.kind = "link";
    c.external = external;
    c.clicked = std::move(opened);
    return add(row, std::move(c));
}

LRESULT Page::draw_radio(NMCUSTOMDRAW& draw) {
    if (draw.dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;
    FillRect(draw.hdc, &draw.rc, surface_);
    bool on = SendMessageW(draw.hdr.hwndFrom, BM_GETCHECK, 0, 0) == BST_CHECKED;
    Gdiplus::Graphics g(draw.hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    float d = (float)px(20), x = (float)draw.rc.left, y = (float)(draw.rc.top + draw.rc.bottom) / 2 - d / 2;
    if (on) {  // an accent ring around a dot in the text-on-accent color
        Gdiplus::SolidBrush ring(gp(palette_.accent)), dot(gp(palette_.accent_text));
        g.FillEllipse(&ring, x, y, d, d);
        float inner = (float)px((draw.uItemState & CDIS_HOT) ? 10 : 8);
        g.FillEllipse(&dot, x + (d - inner) / 2, y + (d - inner) / 2, inner, inner);
    } else {
        Gdiplus::Pen edge(gp(palette_.muted), (float)px(1));
        Gdiplus::SolidBrush fill(gp(palette_.field));
        g.FillEllipse(&fill, x, y, d - 1, d - 1);
        g.DrawEllipse(&edge, x, y, d - 1, d - 1);
    }
    if ((draw.uItemState & CDIS_FOCUS) && focus_cues(draw.hdr.hwndFrom)) {
        Gdiplus::Pen pen(gp(palette_.focus), (float)px(2));
        g.DrawEllipse(&pen, x - px(3), y - px(3), d + px(5), d + px(5));
    }
    return CDRF_SKIPDEFAULT;
}

LRESULT Page::draw_button(NMCUSTOMDRAW& draw, const Control& c) {
    if (draw.dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;
    bool bare = false;  // on the page's background, not a card
    for (auto& r : rows_)
        for (auto& rc : r.controls)
            if (rc.wnd == c.wnd) bare = groups_[r.group].bare;
    if (c.wnd == info_action_.wnd || c.wnd == info_close_.wnd || c.wnd == info_fold_.wnd) {  // the bar's ground
        HBRUSH ground = CreateSolidBrush(info_fill());
        FillRect(draw.hdc, &draw.rc, ground);
        DeleteObject(ground);
    } else {
        FillRect(draw.hdc, &draw.rc, bare ? bg_ : surface_);
    }
    Gdiplus::Graphics g(draw.hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    bool hot = draw.uItemState & CDIS_HOT, pressed = draw.uItemState & CDIS_SELECTED;
    bool ring = (draw.uItemState & CDIS_FOCUS) && focus_cues(draw.hdr.hwndFrom);
    SetBkMode(draw.hdc, TRANSPARENT);
    HGDIOBJ old;
    if (c.kind == "accent" || c.kind == "button") {
        // accent: the accent color, its text on it; button: the field color with a border edge (greta), as the
        // dialogs' Back. Either lighter while the mouse is over it.
        bool off = draw.uItemState & CDIS_DISABLED;  // greyed: no accent, muted text
        bool accent = c.kind == "accent" && !off;
        Gdiplus::RectF r((float)draw.rc.left + 2, (float)draw.rc.top + 2, (float)(draw.rc.right - draw.rc.left) - 5,
                         (float)(draw.rc.bottom - draw.rc.top) - 5);
        Gdiplus::GraphicsPath path;
        rounded(r, (float)px(4), path);
        Gdiplus::SolidBrush fill(gp(accent ? palette_.accent : palette_.field));
        g.FillPath(&fill, &path);
        if (hot || pressed) {
            Gdiplus::SolidBrush veil(accent ? Gdiplus::Color(pressed ? 60 : 30, 255, 255, 255) : gp(palette_.selected));
            g.FillPath(&veil, &path);
        }
        if (!accent && !ring) {
            Gdiplus::Pen edge(gp(palette_.border), 1.0f);
            g.DrawPath(&edge, &path);
        }
        if (ring) {
            Gdiplus::Pen pen(gp(palette_.focus), (float)px(2));
            g.DrawPath(&pen, &path);
        }
        SetTextColor(draw.hdc, accent ? palette_.accent_text : off ? palette_.muted : palette_.text);
        old = SelectObject(draw.hdc, fonts_.text);
        std::wstring text = text_of(c.wnd);
        if (c.external) {  // the text, then the "open in new window" glyph, centered together
            SIZE ts{};
            GetTextExtentPoint32W(draw.hdc, text.c_str(), (int)text.size(), &ts);
            const int glyph = px(14), gap = px(8);
            RECT tr = draw.rc;
            tr.left = (draw.rc.left + draw.rc.right - (ts.cx + gap + glyph)) / 2;
            DrawTextW(draw.hdc, text.c_str(), -1, &tr, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX);
            RECT gr = {tr.left + ts.cx + gap, draw.rc.top, tr.left + ts.cx + gap + glyph, draw.rc.bottom};
            SelectObject(draw.hdc, fonts_.icons);
            const wchar_t open_new = 0xE8A7;
            DrawTextW(draw.hdc, &open_new, 1, &gr, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
        } else {
            DrawTextW(draw.hdc, text.c_str(), -1, &draw.rc, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
        }
    } else if (c.kind == "fold") {  // the info bar's "Details": the word, then a chevron down (open: up)
        if (hot || ring) {
            Gdiplus::RectF r((float)draw.rc.left + 1, (float)draw.rc.top + 1, (float)(draw.rc.right - draw.rc.left) - 3,
                             (float)(draw.rc.bottom - draw.rc.top) - 3);
            Gdiplus::GraphicsPath path;
            rounded(r, (float)px(4), path);
            Gdiplus::SolidBrush veil(gp(palette_.selected));
            if (hot) g.FillPath(&veil, &path);
            if (ring) {
                Gdiplus::Pen pen(gp(palette_.focus), (float)px(2));
                g.DrawPath(&pen, &path);
            }
        }
        RECT r = draw.rc;
        r.left += px(6);
        SetTextColor(draw.hdc, palette_.text);
        old = SelectObject(draw.hdc, fonts_.small);
        DrawTextW(draw.hdc, L"Details", -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        r.left = r.right - px(20);
        SelectObject(draw.hdc, fonts_.icons);
        const wchar_t chevron = info_open_ ? 0xE70E : 0xE70D;  // ChevronUp, ChevronDown: in both icon fonts
        DrawTextW(draw.hdc, &chevron, 1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    } else {  // a link: the chevron, as in Windows' Settings; an expander: down while open
        if (hot || ring) {
            Gdiplus::RectF r((float)draw.rc.left + 1, (float)draw.rc.top + 1, (float)(draw.rc.right - draw.rc.left) - 3,
                             (float)(draw.rc.bottom - draw.rc.top) - 3);
            Gdiplus::GraphicsPath path;
            rounded(r, (float)px(4), path);
            Gdiplus::SolidBrush fill(gp(palette_.selected));
            if (hot) g.FillPath(&fill, &path);
            if (ring && c.kind != "link") {  // a link's ring is around its whole row: paint()
                Gdiplus::Pen pen(gp(palette_.focus), (float)px(2));
                g.DrawPath(&pen, &path);
            }
        }
        SetTextColor(draw.hdc, palette_.text);
        old = SelectObject(draw.hdc, fonts_.icons);
        // Cancel (✕), OpenInNewWindow, ChevronDown, ChevronRight: in both icon fonts
        const wchar_t chevron = c.kind == "close"                ? 0xE711
                                : c.external                     ? 0xE8A7
                                : c.kind == "expander" && c.open ? 0xE70D
                                                                 : 0xE76C;
        DrawTextW(draw.hdc, &chevron, 1, &draw.rc, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
    }
    SelectObject(draw.hdc, old);
    return CDRF_SKIPDEFAULT;
}

HWND Page::add_keys(RowId row, const std::string& keys, std::function<void(const std::string&)> changed) {
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = keys_proc;
        wc.hInstance = inst_;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"rty-keys";
        RegisterClassW(&wc);
        registered = true;
    }
    Control c;
    c.wnd = CreateWindowExW(0, L"rty-keys", L"", WS_CHILD, 0, 0, 0, 0, wnd_, nullptr, inst_, nullptr);
    SetWindowLongPtrW(c.wnd, GWLP_USERDATA, (LONG_PTR)this);
    c.width = px(180);
    c.kind = "keys";
    c.keyed = std::move(changed);
    HWND chips = add(row, std::move(c));
    set_keys(chips, keys);
    HWND button = add_button(row, L"Change", [this, chips] {
        Control* k = find(chips);
        if (k && k->capturing)
            set_keys(chips, k->keys);  // Cancel
        else
            capture_keys(chips);
    });
    find(chips)->button = button;
    return chips;
}

void Page::set_keys(HWND chips, const std::string& keys) {
    if (Control* c = find(chips)) {
        c->capturing = false;
        c->keys = keys;
        if (c->button) SetWindowTextW(c->button, L"Change");
    }
    SetWindowTextW(chips, keys.empty() ? L"None" : widen(keys).c_str());
    InvalidateRect(chips, nullptr, TRUE);
}

std::wstring Page::capture_keys(HWND chips) {
    Control* c = find(chips);
    if (!c) return L"";
    c->capturing = true;
    if (c->button) SetWindowTextW(c->button, L"Cancel");  // a way out for the mouse, as Esc is for the keyboard
    SetFocus(chips);
    InvalidateRect(chips, nullptr, TRUE);
    return c->button ? text_of(c->button) : L"";
}

LRESULT CALLBACK Page::keys_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* self = (Page*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    Control* c = self ? self->find(hwnd) : nullptr;
    if (!c) return DefWindowProcW(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_GETDLGCODE:  // while capturing, every key is ours: Tab and Esc too
        return c->capturing ? DLGC_WANTALLKEYS : 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN: {
        if (!c->capturing) break;
        UINT vk = (UINT)wp;
        if (vk == VK_CONTROL || vk == VK_MENU || vk == VK_SHIFT || vk == VK_LWIN || vk == VK_RWIN) return 0;
        if (vk == VK_ESCAPE) {
            self->set_keys(hwnd, c->keys);
            return 0;
        }
        std::string keys;  // Backspace: none
        if (vk != VK_BACK) {
            hotkey::Combo combo{(GetKeyState(VK_CONTROL) < 0 ? (UINT)MOD_CONTROL : 0) |
                                    (GetKeyState(VK_MENU) < 0 ? (UINT)MOD_ALT : 0) |
                                    (GetKeyState(VK_SHIFT) < 0 ? (UINT)MOD_SHIFT : 0) |
                                    (GetKeyState(VK_LWIN) < 0 || GetKeyState(VK_RWIN) < 0 ? (UINT)MOD_WIN : 0),
                                vk};
            keys = hotkey::format(combo);
            // shortcut: a shortcut already registered (ours or another app's) never reaches us here: Windows hands it
            // to its owner. Unregister ours while capturing if users trip over it.
            if (keys.empty()) return 0;  // a key without a name in hotkey.h: keep waiting
        }
        c->capturing = false;
        if (c->button) SetWindowTextW(c->button, L"Change");
        InvalidateRect(hwnd, nullptr, TRUE);
        if (c->keyed) c->keyed(keys);  // the owner checks them and shows what it kept with set_keys()
        return 0;
    }
    case WM_CHAR:
    case WM_SYSCHAR:
        if (c->capturing) return 0;  // no beep, no menu
        break;
    case WM_SETFOCUS:
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    case WM_KILLFOCUS:
        // Elsewhere cancels; not Cancel itself, whose click does that (it would start a new capture instead).
        if (c->capturing && (HWND)wp != c->button) self->set_keys(hwnd, c->keys);
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        draw_and_commit(dc, ps.rcPaint, [&](HDC mem) { self->paint_keys(*c, mem); });
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_PRINTCLIENT:
        self->paint_keys(*c, (HDC)wp);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void Page::paint_keys(const Control& c, HDC dc) {
    RECT rc;
    GetClientRect(c.wnd, &rc);
    FillRect(dc, &rc, surface_);
    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ old = SelectObject(dc, fonts_.text);
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    if (c.capturing) {  // a field with an accent edge and the prompt
        Gdiplus::RectF r(1, 1, (float)rc.right - 3, (float)rc.bottom - 3);
        Gdiplus::GraphicsPath path;
        rounded(r, (float)px(4), path);
        Gdiplus::SolidBrush fill(gp(palette_.field));
        g.FillPath(&fill, &path);
        Gdiplus::Pen edge(gp(palette_.accent), (float)px(2));
        g.DrawPath(&edge, &path);
        SetTextColor(dc, palette_.muted);
        DrawTextW(dc, L"Press the new keys", -1, &rc, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
        SelectObject(dc, old);
        return;
    }
    std::wstring keys = text_of(c.wnd);
    std::vector<std::wstring> parts;
    for (size_t at = 0;;) {
        size_t plus = keys.find(L'+', at + 1);  // "+" itself may be a key: never split right at a key's start
        parts.push_back(keys.substr(at, plus == std::wstring::npos ? std::wstring::npos : plus - at));
        if (plus == std::wstring::npos) break;
        at = plus + 1;
    }
    // Right-aligned chips: each key in a rounded box, 4 px apart; "None" muted.
    std::vector<int> widths;
    int total = 0;
    for (auto& p : parts) {
        SIZE s{};
        GetTextExtentPoint32W(dc, p.c_str(), (int)p.size(), &s);
        widths.push_back(std::max((int)s.cx + px(16), px(28)));
        total += widths.back() + px(4);
    }
    int x = rc.right - total + px(4), h = px(28), y = (rc.bottom - h) / 2;
    bool ring = GetFocus() == c.wnd && focus_cues(c.wnd);
    for (size_t i = 0; i < parts.size(); ++i) {
        Gdiplus::RectF r((float)x, (float)y, (float)widths[i] - 1, (float)h - 1);
        Gdiplus::GraphicsPath path;
        rounded(r, (float)px(4), path);
        Gdiplus::SolidBrush fill(gp(palette_.field));
        g.FillPath(&fill, &path);
        Gdiplus::Pen edge(gp(ring ? palette_.focus : palette_.border), (float)px(ring ? 2 : 1));
        g.DrawPath(&edge, &path);
        RECT tr = {x, y, x + widths[i], y + h};
        SetTextColor(dc, c.keys.empty() ? palette_.muted : palette_.text);
        DrawTextW(dc, parts[i].c_str(), -1, &tr, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
        x += widths[i] + px(4);
    }
    SelectObject(dc, old);
}

Page::RowId Page::advanced_row(const std::wstring& description, std::function<void(bool)> changed) {
    group(L"");
    RowId r = row(L"Show advanced settings", description);
    on_advanced_ = std::move(changed);
    advanced_toggle_ = add_toggle(r, advanced_, [this](bool on) {
        set_advanced(on);
        if (on_advanced_) on_advanced_(on);
    });
    return r;
}

void Page::set_advanced(bool on) {
    advanced_ = on;
    if (advanced_toggle_) {
        SendMessageW(advanced_toggle_, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
        InvalidateRect(advanced_toggle_, nullptr, TRUE);
    }
    arrange();
}

void Page::info(Info kind, const std::wstring& text, const std::wstring& title, const std::wstring& action,
                std::function<void()> on_action, std::function<void()> on_close, const std::wstring& details) {
    info_ = text.empty() && title.empty() ? Info::None : kind;
    info_text_ = info_ == Info::None ? L"" : text;
    info_title_ = info_ == Info::None ? L"" : title;
    std::wstring folded = info_ == Info::None ? L"" : details;
    if (folded != info_details_) info_open_ = false;  // another reason: folded again
    info_details_ = folded;
    if (!info_action_.wnd) {  // made once, shown while the bar has them
        info_title_wnd_ = make(L"STATIC", L"", SS_LEFT | SS_NOPREFIX);
        SendMessageW(info_title_wnd_, WM_SETFONT, (WPARAM)fonts_.heading, FALSE);
        info_line_wnd_ = make(L"STATIC", L"", SS_LEFT | SS_NOPREFIX);
        info_details_wnd_ = make(L"STATIC", L"", SS_LEFT | SS_NOPREFIX | SS_EDITCONTROL);  // paths break anywhere
        SendMessageW(info_details_wnd_, WM_SETFONT, (WPARAM)fonts_.small, FALSE);
        info_action_.wnd = make(L"BUTTON", L"", WS_TABSTOP | BS_PUSHBUTTON);
        info_action_.kind = "button";
        info_close_.wnd = make(L"BUTTON", L"Close", WS_TABSTOP | BS_PUSHBUTTON);  // its name for screen readers
        info_close_.kind = "close";
        info_close_.width = px(CONTROL_H);
        info_fold_.wnd = make(L"BUTTON", L"Details", WS_TABSTOP | BS_PUSHBUTTON);
        info_fold_.kind = "fold";
        info_fold_.width = text_width(info_fold_.wnd, L"Details") + px(28);  // and its chevron
        info_fold_.clicked = [this] {
            info_open_ = !info_open_;
            arrange();
            InvalidateRect(wnd_, nullptr, TRUE);
        };
        // First on the page, before the rows made earlier: read and tabbed to in this order (Ben).
        for (HWND h :
             {info_close_.wnd, info_details_wnd_, info_fold_.wnd, info_action_.wnd, info_line_wnd_, info_title_wnd_})
            SetWindowPos(h, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    SetWindowTextW(info_title_wnd_, info_title_.c_str());
    SetWindowTextW(info_line_wnd_, info_text_.c_str());
    SetWindowTextW(info_details_wnd_, info_details_.c_str());
    SetWindowTextW(info_close_.wnd, (L"Close: " + (info_title_.empty() ? info_text_ : info_title_)).c_str());
    std::wstring button = info_ == Info::None ? L"" : action;
    SetWindowTextW(info_action_.wnd, button.c_str());
    info_action_.width = button.empty() ? 0 : std::max(px(96), text_width(info_action_.wnd, button) + px(32));
    info_action_.clicked = button.empty() ? nullptr : std::move(on_action);
    info_close_.clicked = nullptr;
    if (info_ != Info::None && on_close)
        info_close_.clicked = [this, on_close = std::move(on_close)] {
            info(Info::None, L"");
            on_close();
        };
    arrange();
}

bool Page::info_click(const std::string& which) {
    Control& c = which == "close" ? info_close_ : which == "details" ? info_fold_ : info_action_;
    if (!c.clicked || (&c == &info_fold_ && info_details_.empty())) return false;
    auto clicked = c.clicked;  // it may replace itself (info())
    clicked();
    return true;
}

Page::Control* Page::find(HWND wnd) {
    if (wnd && wnd == info_action_.wnd) return &info_action_;
    if (wnd && wnd == info_close_.wnd) return &info_close_;
    if (wnd && wnd == info_fold_.wnd) return &info_fold_;
    for (auto& r : rows_)
        for (auto& c : r.controls)
            if (c.wnd == wnd) return &c;
    return nullptr;
}

bool Page::row_shown(const Row& r) const {
    if (r.hidden) return false;
    if (groups_[r.group].advanced && !advanced_) return false;
    if (r.parent < 0) return true;
    const Row& p = rows_[r.parent];
    for (auto& c : p.controls)
        if ((c.kind == "toggle" && SendMessageW(c.wnd, BM_GETCHECK, 0, 0) != BST_CHECKED) ||
            (c.kind == "expander" && !c.open))
            return false;
    return row_shown(p);
}

void Page::arrange() {
    RECT client;
    GetClientRect(wnd_, &client);
    const int height_was = height_;
    // A text line's height: multi-line text boxes are so many of them.
    HDC mdc = GetDC(wnd_);
    HGDIOBJ mold = SelectObject(mdc, fonts_.text);
    TEXTMETRICW mtm{};
    GetTextMetricsW(mdc, &mtm);
    SelectObject(mdc, mold);
    ReleaseDC(wnd_, mdc);
    auto area_h = [&](const Control& c) { return c.lines * (int)mtm.tmHeight + px(16); };
    // Room for the scroll bar only when the page scrolls: laid out without it first, again with it if too tall.
    int intro_w = 0;
    for (int gap = 0;; gap = px(RIGHT_GAP)) {
        const int width = std::max((int)client.right - gap, px(300));
        HDC dc = GetDC(wnd_);
        int y = 0;
        if (intro_) {  // above the info bar: what the page is for
            intro_w = width;
            intro_h_ = wrapped_height(dc, fonts_.text, text_of(intro_), width);
            y = intro_h_ + px(GROUP_GAP - 4);
        }
        info_rect_ = info_details_rect_ = info_title_rect_ = info_line_rect_ = {};
        if (info_ != Info::None) {  // text beside the icon, wrapped, left of the bar's buttons
            int text_w = width - px(PAD * 2 + 32) - info_buttons_w(), left = px(PAD + 32);
            int title_h = info_title_.empty() ? 0 : wrapped_height(dc, fonts_.heading, info_title_, text_w);
            info_title_rect_ = {left, y + px(12), left + text_w, y + px(12) + title_h};
            int line_top = info_title_rect_.bottom + (title_h ? px(4) : 0);
            info_line_rect_ = {left, line_top, left + text_w,
                               line_top + wrapped_height(dc, fonts_.text, info_text_, text_w)};
            int h = info_line_rect_.bottom - y + px(12);
            if (!info_details_.empty()) {  // "Details" under the text; open, the reason under it
                int top = y + h - px(12) + px(4), bottom = top + px(24);
                if (info_open_) {
                    HGDIOBJ old = SelectObject(dc, fonts_.small);
                    RECT r = {px(PAD + 32), bottom, px(PAD + 32) + std::max(text_w, 1), bottom};
                    DrawTextW(dc, info_details_.c_str(), -1, &r,
                              DT_CALCRECT | DT_WORDBREAK | DT_EDITCONTROL | DT_NOPREFIX);  // paths break anywhere
                    SelectObject(dc, old);
                    info_details_rect_ = {r.left, bottom, r.left + text_w, r.bottom};
                    bottom = r.bottom;
                }
                h = bottom - y + px(12);
            }
            info_rect_ = {0, y, width, y + std::max(h, px(48))};
            y = info_rect_.bottom + px(GROUP_GAP);
        }
        for (size_t g = 0; g < groups_.size(); ++g) {
            Group& group = groups_[g];
            group.card = group.heading_rect = {};
            bool any = false;
            for (auto& r : rows_) any |= r.group == (int)g && row_shown(r);
            if (!any) continue;
            if (y > 0) y += g == 0 || groups_[g].heading.empty() ? px(4) : px(GROUP_GAP - 4);
            if (!group.heading.empty()) {
                group.heading_rect = {0, y, width, y + px(HEADING)};
                y += px(HEADING);
            }
            group.card = {0, y, width, y};
            // The card's drop-downs share one width, its widest (greta): their left edges line up.
            int dropdown_w = 0;
            for (auto& r : rows_)
                if (r.group == (int)g && row_shown(r))
                    for (auto& c : r.controls)
                        if (c.kind == "dropdown") dropdown_w = std::max(dropdown_w, c.width);
            for (auto& r : rows_) {
                if (r.group != (int)g) continue;
                r.shown = row_shown(r);
                if (!r.shown) continue;
                if (int h = special_height(r, width)) {
                    r.rect = {0, y, width, y + h};
                    y += h;
                    continue;
                }
                int indent = r.parent >= 0 ? px(NEST) : 0;
                // Drop-downs give way when the controls pass 55 % of the row; a path only down to its label's width (at
                // least 30 % of the row stays for the label and its description).
                const int inner = width - px(PAD * 2) - indent;
                const int path_avail =
                    inner - std::max(text_width(r.label, text_of(r.label)) + px(PAD), inner * 30 / 100);
                int controls = 0;
                for (auto& c : r.controls) {
                    c.shown_w = c.kind == "dropdown"
                                    ? dropdown_w
                                    : c.width;  // a path: its width is the most, a short one takes only its text's
                    if (c.kind == "path") c.shown_w = std::min(c.width, text_width(c.wnd, text_of(c.wnd)) + px(4));
                    if (c.kind == "area") continue;  // under the label, not beside it
                    controls += c.shown_w + (c.value ? px(SLIDER_VALUE_W + 8) : 0) + px(8);
                }
                if (r.icon) controls += px(36);
                for (auto& c : r.controls) {
                    if (c.kind != "dropdown" && c.kind != "path") continue;
                    int min = c.kind == "dropdown" ? px(DROPDOWN_MIN) : px(120);
                    int avail = c.kind == "dropdown" ? inner * 55 / 100 : path_avail;
                    int give = std::min(c.shown_w - min, controls - avail);
                    if (give <= 0) continue;
                    c.shown_w -= give;
                    controls -= give;
                }
                int text_w = width - px(PAD * 2) - indent - controls - px(PAD);
                int label_h = wrapped_height(dc, fonts_.text, text_of(r.label), text_w);
                int desc_h = r.description ? wrapped_height(dc, fonts_.small, text_of(r.description), text_w) : 0;
                int h = std::max(px(r.description ? ROW_MIN_DESC : ROW_MIN), label_h + desc_h + px(24));
                for (auto& c : r.controls)
                    if (c.kind == "area") h = px(12) + label_h + desc_h + px(8) + area_h(c) + px(16);
                r.rect = {0, y, width, y + h};
                y += h;
            }
            // ... and when one gave way to its long label, the others give the same.
            int common = dropdown_w;
            for (auto& r : rows_)
                if (r.group == (int)g && r.shown)
                    for (auto& c : r.controls)
                        if (c.kind == "dropdown") common = std::min(common, c.shown_w);
            for (auto& r : rows_)
                if (r.group == (int)g && r.shown)
                    for (auto& c : r.controls)
                        if (c.kind == "dropdown") c.shown_w = common;
            group.card.bottom = y;
        }
        footnote_rect_ = {};
        if (!footnote_.empty()) {
            y += px(12);
            footnote_rect_ = {px(4), y, width, y + wrapped_height(dc, fonts_.small, footnote_, width - px(4))};
            y = footnote_rect_.bottom;
        }
        ReleaseDC(wnd_, dc);
        height_ = y + px(GROUP_GAP);
        if (gap || height_ <= (int)client.bottom) break;
    }

    RECT rc;
    GetClientRect(wnd_, &rc);
    scroll_ = std::clamp(scroll_, 0, std::max(0, height_ - (int)rc.bottom));
    SCROLLINFO si{sizeof si, SIF_RANGE | SIF_PAGE | SIF_POS, 0, height_ - 1, (UINT)rc.bottom, scroll_};
    SetScrollInfo(wnd_, SB_VERT, &si, TRUE);  // hides itself when everything fits

    HDC tdc = GetDC(wnd_);
    HGDIOBJ old_font = SelectObject(tdc, fonts_.text);
    TEXTMETRICW tm{};
    GetTextMetricsW(tdc, &tm);
    SelectObject(tdc, old_font);
    ReleaseDC(wnd_, tdc);
    const int line_h = tm.tmHeight;
    HDWP defer = BeginDeferWindowPos(64);
    auto place = [&](HWND h, int x, int top, int w, int hgt, bool show) {
        defer =
            DeferWindowPos(defer, h, nullptr, x, top - scroll_, w, hgt,
                           SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS | (show ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
    };
    if (intro_) place(intro_, 0, 0, intro_w, intro_h_, true);
    {  // the info bar's buttons, right to left: the ✕, then the action; beside the text, above "Details"
        int fold_top = (info_open_ ? info_details_rect_.top : info_rect_.bottom - px(12)) - px(24);
        int right = info_rect_.right - px(PAD),
            mid = (info_rect_.top + (info_details_.empty() ? info_rect_.bottom : fold_top + px(8))) / 2;
        for (Control* c : {&info_close_, &info_action_}) {
            if (!c->wnd) continue;
            bool show = info_ != Info::None && c->clicked;
            place(c->wnd, right - c->width, mid - px(CONTROL_H) / 2, c->width, px(CONTROL_H), show);
            if (show) right -= c->width + px(8);
        }
        if (info_fold_.wnd) {  // under the text, at its left; the texts as static texts, for screen readers
            bool on = info_ != Info::None;
            place(info_fold_.wnd, info_rect_.left + px(PAD + 32) - px(6), fold_top, info_fold_.width, px(24),
                  on && !info_details_.empty());
            for (auto [h, r, show] : {std::tuple{info_title_wnd_, info_title_rect_, on && !info_title_.empty()},
                                      std::tuple{info_line_wnd_, info_line_rect_, on && !info_text_.empty()},
                                      std::tuple{info_details_wnd_, info_details_rect_, on && info_open_}})
                place(h, r.left, r.top, r.right - r.left, r.bottom - r.top, show);
        }
    }
    for (auto& r : rows_) {
        bool show = r.shown && !IsRectEmpty(&groups_[r.group].card);
        if (!r.controls.empty() && (r.controls[0].kind == "block" || r.controls[0].kind == "card")) {
            place(r.label, 0, r.rect.top, 0, 0, false);  // no label column
            if (r.controls[0].kind == "block") {
                place(r.controls[0].wnd, r.rect.left, r.rect.top, r.rect.right - r.rect.left,
                      r.rect.bottom - r.rect.top, show);
                continue;
            }
            int n = 0, w = r.rect.right - r.rect.left;
            for (auto& c : r.controls) n += !c.hidden;
            int per = std::clamp(w / px(CARD_MIN_W + CARD_GAP), 1, std::max(n, 1));
            int cw = (w - (per - 1) * px(CARD_GAP)) / per, i = 0;
            for (auto& c : r.controls) {
                place(c.wnd, (i % per) * (cw + px(CARD_GAP)), r.rect.top + (i / per) * px(CARD_H + CARD_GAP), cw,
                      px(CARD_H), show && !c.hidden);
                i += !c.hidden;
            }
            continue;
        }
        int indent = r.parent >= 0 ? px(NEST) : 0;
        int right = r.rect.right - px(PAD);
        int mid = (r.rect.top + r.rect.bottom) / 2;
        int text_x = px(PAD) + indent;
        const Control* pill = nullptr;
        for (auto it = r.controls.rbegin(); it != r.controls.rend(); ++it) {  // right to left; a radio at the left
            if (it->kind == "badge") {                                        // after the label, below
                pill = &*it;
                continue;
            }
            if (it->kind == "area") continue;  // placed under the label, below
            if (it->left) {                    // at the left, before the label
                place(it->wnd, text_x, mid - px(CONTROL_H) / 2, it->shown_w, px(CONTROL_H), show);
                text_x += it->shown_w + px(8);
                continue;
            }
            if (it->kind == "radio" || it->kind == "expander") {
                place(it->wnd, text_x, mid - px(CONTROL_H) / 2, px(20), px(CONTROL_H), show);
                text_x += px(32);
                continue;
            }
            if (it->value) {
                place(it->value, right - px(SLIDER_VALUE_W), mid - px(CONTROL_H) / 2, px(SLIDER_VALUE_W), px(CONTROL_H),
                      show);
                right -= px(SLIDER_VALUE_W + 8);
            }
            int w = it->shown_w, top = mid - px(CONTROL_H) / 2;
            if (boxed(*it)) {  // the field is painted; the edit sits in it, one line high, centered
                it->box = {right - w, top, right, top + px(CONTROL_H)};
                place(it->wnd, right - w + px(10), mid - line_h / 2, w - px(20), line_h, show);
            } else {
                int h = it->kind == "dropdown" ? px(300) : px(CONTROL_H);  // a combo's height includes its list
                place(it->wnd, right - w, top, w, h, show);
            }
            right -= w + px(8);
        }
        if (r.icon) {  // after a radio, before the label
            place(r.icon, text_x, mid - px(CONTROL_H) / 2, px(20), px(CONTROL_H), show);
            text_x += px(36);
        }
        int text_w = right - text_x - px(8);
        HDC hdc = GetDC(wnd_);
        int label_h = wrapped_height(hdc, fonts_.text, text_of(r.label), text_w);
        int desc_h = r.description ? wrapped_height(hdc, fonts_.small, text_of(r.description), text_w) : 0;
        ReleaseDC(wnd_, hdc);
        Control* area = nullptr;
        for (auto& c : r.controls)
            if (c.kind == "area") area = &c;
        int top = area ? r.rect.top + px(12) : mid - (label_h + (desc_h ? desc_h + px(2) : 0)) / 2;
        int label_w = text_w;
        if (pill) {  // the label as wide as its text, the pill beside it (shortcut: a label that wraps isn't measured)
            label_w = std::min(text_w - pill->width - px(8), text_width(r.label, text_of(r.label)) + px(2));
            place(pill->wnd, text_x + label_w + px(8), top + label_h / 2 - px(11), pill->width, px(22), show);
        }
        place(r.label, text_x, top, label_w, label_h, show);
        if (r.description) place(r.description, text_x, top + label_h + px(2), text_w, desc_h, show);
        if (area) {  // the field across the row under the text, the edit inside it
            int y = top + label_h + (desc_h ? desc_h + px(2) : 0) + px(8);
            area->box = {px(PAD) + indent, y, r.rect.right - px(PAD), y + area_h(*area)};
            place(area->wnd, area->box.left + px(10), y + px(7), area->box.right - area->box.left - px(20),
                  area_h(*area) - px(14), show);
        }
    }
    moving_ = true;  // a drop-down paints as it moves, before the page under it: the page's picture has it (#362)
    EndDeferWindowPos(defer);
    moving_ = false;
    redraw_all();
    if (height_ != height_was && height_changed) height_changed(height_);  // last: it may resize the page
}

void Page::footnote(const std::wstring& text) {
    footnote_ = text;
    arrange();
}

void Page::scroll_to_bottom() { SendMessageW(wnd_, WM_VSCROLL, SB_BOTTOM, 0); }

static const UINT_PTR FLASH_TIMER = 1;  ///< ends reveal()'s outline
static const UINT FLASH_MS = 900;       ///< how long it shows

Page* Page::of(HWND wnd) {
    wchar_t name[16] = L"";
    GetClassNameW(wnd, name, 16);
    return wnd && wcscmp(name, L"rty-page") == 0 ? (Page*)GetWindowLongPtrW(wnd, GWLP_USERDATA) : nullptr;
}

std::vector<Page::Entry> Page::entries() const {
    std::vector<Entry> out;
    for (size_t i = 0; i < rows_.size(); ++i) {
        const Row& r = rows_[i];
        Entry e;
        e.row = (int)i;
        e.id = r.id;
        e.advanced = groups_[r.group].advanced;
        if (!r.controls.empty() && r.controls[0].kind == "block") continue;
        bool link = false, only = true;  // a row that only opens another page: that page is found itself
        for (auto& c : r.controls) {
            link |= c.kind == "link";
            only &= c.kind == "link" || c.kind == "text";
        }
        if (link && only) continue;
        if (!r.controls.empty() && r.controls[0].kind == "card") {  // the cards go by their heading
            e.label = groups_[r.group].heading;
            for (auto& c : r.controls) e.choices.push_back(text_of(c.wnd));
        } else {
            e.group = groups_[r.group].heading;
            e.label = text_of(r.label);
            if (r.description) e.description = text_of(r.description);
            for (auto& c : r.controls) {
                if (c.kind != "dropdown") continue;
                int n = (int)SendMessageW(c.wnd, CB_GETCOUNT, 0, 0);
                for (int k = 0; k < n; ++k) {
                    std::wstring item((size_t)std::max(0, (int)SendMessageW(c.wnd, CB_GETLBTEXTLEN, k, 0)), L'\0');
                    SendMessageW(c.wnd, CB_GETLBTEXT, k, (LPARAM)item.data());
                    e.choices.push_back(item.c_str());
                }
            }
        }
        if (!e.label.empty()) out.push_back(e);
    }
    return out;
}

void Page::reveal(int row) {
    if (row < 0 || row >= (int)rows_.size()) return;
    if (groups_[rows_[row].group].advanced && !advanced_) set_advanced(true);
    arrange();
    while (!rows_[row].shown && rows_[row].parent >= 0) row = rows_[row].parent;  // nested under a switch that's off
    RECT rc;
    GetClientRect(wnd_, &rc);
    const RECT& at = rows_[row].rect;
    if (at.top - px(GROUP_GAP) < scroll_ || at.bottom > scroll_ + rc.bottom) {  // a third down, as Windows' Settings
        scroll_ = at.top - rc.bottom / 3;
        arrange();  // clamps it
    }
    flash_ = row;
    InvalidateRect(wnd_, nullptr, TRUE);
    SetTimer(wnd_, FLASH_TIMER, FLASH_MS, nullptr);
    // The keyboard goes to the setting itself (ben): its first control that takes it; key chips: their Change….
    for (auto& c : rows_[row].controls) {
        HWND w = (GetWindowLongPtrW(c.wnd, GWL_STYLE) & WS_TABSTOP) ? c.wnd : c.button;
        if (w && IsWindowVisible(w) && IsWindowEnabled(w)) {
            SetFocus(w);
            break;
        }
    }
}

COLORREF Page::info_fill() const {  // greta's F4: Windows 11's InfoBar colors
    if (info_ == Info::Error) return palette_.dark ? RGB(0x44, 0x27, 0x26) : RGB(0xfd, 0xe7, 0xe9);
    if (info_ == Info::Warning) return palette_.dark ? RGB(0x43, 0x35, 0x19) : RGB(0xff, 0xf4, 0xce);
    return palette_.dark ? RGB(0x1f, 0x2a, 0x33) : RGB(0xf0, 0xf6, 0xfc);
}

void Page::keep_in_view(HWND control) {
    for (auto& r : rows_)
        for (auto& c : r.controls) {
            if (!r.shown || (c.wnd != control && c.button != control)) continue;
            RECT rc;
            GetClientRect(wnd_, &rc);
            int top = r.rect.top - px(8), bottom = r.rect.bottom + px(8);
            if (top < scroll_)
                scroll_ = std::max(0, top);
            else if (bottom > scroll_ + rc.bottom)
                scroll_ = bottom - rc.bottom;
            else
                return;
            arrange();  // clamps it
            return;
        }
}

bool Page::scroll_to(const std::string& label) {
    if (label == "top" || label == "bottom") {
        SendMessageW(wnd_, WM_VSCROLL, label == "top" ? SB_TOP : SB_BOTTOM, 0);
        return true;
    }
    auto lower = [](std::string s) {
        for (auto& ch : s) ch = (char)tolower((unsigned char)ch);
        return s;
    };
    for (auto& g : groups_)  // a group's heading ("More models"), as shown
        if (!IsRectEmpty(&g.heading_rect) && lower(narrow(g.heading)) == lower(label)) {
            scroll_ = std::max(0, (int)g.heading_rect.top - px(8));
            arrange();
            return true;
        }
    for (auto& r : rows_)
        if (r.shown && lower(narrow(text_of(r.label))) == lower(label)) {
            scroll_ = std::max(0, (int)r.rect.top - px(8));
            arrange();  // clamps it
            return true;
        }
    return false;
}

std::vector<std::string> Page::describe() const {
    std::vector<std::string> out;
    if (intro_) out.push_back("intro: " + narrow(text_of(intro_)));
    if (info_ != Info::None) {  // "info: <title> · <text>: <button> close": what the bar says and can do
        std::wstring said = info_title_.empty() ? info_text_ : info_title_ + L" \u00b7 " + info_text_;
        std::replace(said.begin(), said.end(), L'\n', L' ');  // one line, a paragraph's gap one space
        said.erase(std::unique(said.begin(), said.end(), [](wchar_t a, wchar_t b) { return a == L' ' && b == L' '; }),
                   said.end());
        std::string line = "info: " + narrow(said) + ":";
        if (info_action_.clicked) line += " " + narrow(text_of(info_action_.wnd));
        if (info_close_.clicked) line += " close";
        if (!info_details_.empty()) line += info_open_ ? " details: " + narrow(info_details_) : " details";
        out.push_back(line);
    }
    for (auto& r : rows_) {
        if (!r.shown || IsRectEmpty(&groups_[r.group].card)) continue;
        if (!r.controls.empty() && r.controls[0].kind == "block") {
            out.push_back("block: " + narrow(text_of(r.controls[0].wnd)));
            continue;
        }
        if (!r.controls.empty() && r.controls[0].kind == "card") {  // "cards: A* | B", * the picked one
            std::string line = groups_[r.group].heading.empty() ? "" : narrow(groups_[r.group].heading) + " › ";
            line += "cards:";
            const char* sep = " ";
            for (auto& c : r.controls) {
                if (c.hidden) continue;
                line +=
                    sep + narrow(text_of(c.wnd)) + (SendMessageW(c.wnd, BM_GETCHECK, 0, 0) == BST_CHECKED ? "*" : "");
                sep = " | ";
            }
            out.push_back(line);
            continue;
        }
        std::string line = r.parent >= 0 ? "  " : "";
        if (!groups_[r.group].heading.empty()) line += narrow(groups_[r.group].heading) + " › ";
        line += narrow(text_of(r.label)) + ":";
        for (auto& c : r.controls) line += " " + c.kind + (c.greyed ? "(greyed)" : "");
        out.push_back(line);
    }
    return out;
}

LRESULT CALLBACK Page::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    auto* self = (Page*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    return self && self->wnd_ ? self->handle(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

/// Opens a drop-down's list at once, not with Windows' slide: the list's window has its full size from the start, so
/// its outline and shadow stood there empty for 170 ms while the items slid in. On the list from CBN_DROPDOWN until the
/// combo box has placed it: shown by us then, Windows has nothing left to animate.
/// @wndproc
static LRESULT CALLBACK open_at_once(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
    if (msg != WM_WINDOWPOSCHANGED && msg != WM_NCDESTROY) return result;
    RemoveWindowSubclass(hwnd, open_at_once, 0);
    if (msg == WM_WINDOWPOSCHANGED) {
        const DWORD CLOAK = 13;  // DWMWA_CLOAK: off the screen until its items are painted
        BOOL on = TRUE, off = FALSE;
        DwmSetWindowAttribute(hwnd, CLOAK, &on, sizeof on);
        ShowWindow(hwnd, SW_SHOWNA);
        UpdateWindow(hwnd);
        DwmSetWindowAttribute(hwnd, CLOAK, &off, sizeof off);
    }
    return result;
}

LRESULT Page::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_COMMAND: {
        Control* c = find((HWND)lp);
        if (!c) return 0;
        WORD code = HIWORD(wp);
        if (boxed(*c) && (code == EN_SETFOCUS || code == EN_KILLFOCUS)) {  // the field's bottom line shows focus
            RECT box = c->box;
            OffsetRect(&box, 0, -scroll_);
            InvalidateRect(wnd_, &box, TRUE);
        }
        if (code == EN_KILLFOCUS && c->leave) c->leave();
        if (c->kind == "toggle" && code == BN_CLICKED) {
            InvalidateRect(c->wnd, nullptr, TRUE);
            bool on = SendMessageW(c->wnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
            if (c->toggled) c->toggled(on);
            if (c->wnd != advanced_toggle_) arrange();  // rows nested under it show or hide
        } else if (c->kind == "dropdown" && (code == CBN_DROPDOWN || code == CBN_CLOSEUP)) {
            // While open, ODS_SELECTED is the item under the mouse or arrow keys: the bar stays on the pick.
            if (code == CBN_DROPDOWN) {
                c->picked_at = (int)SendMessageW(c->wnd, CB_GETCURSEL, 0, 0);
                c->dropped = true;
                c->escaped = false;
                GetCursorPos(&g_list_mouse);
                COMBOBOXINFO info{sizeof info};
                RECT box;
                if (GetComboBoxInfo(c->wnd, &info) && GetWindowRect(c->wnd, &box)) {
                    // Opened where it was last, the list wouldn't be moved, and open_at_once would hear of it too late.
                    // It never opens over its box: from there, placing it is always a move.
                    SetWindowPos(info.hwndList, nullptr, box.left, box.top, 0, 0,
                                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
                    SetWindowSubclass(info.hwndList, open_at_once, 0, 0);
                }
            }
            InvalidateRect(c->wnd, nullptr, FALSE);  // pressed or not
            if (code == CBN_CLOSEUP && c->dropped) {
                // Now it's picked: by Enter or a click, or where the keys left it on Tab or a click elsewhere, as in
                // Windows' own drop-downs. Those keep it on Esc too.
                c->dropped = false;
                const int now = c->escaped ? c->picked_at : (int)SendMessageW(c->wnd, CB_GETCURSEL, 0, 0);
                SendMessageW(c->wnd, CB_SETCURSEL, (WPARAM)now, 0);  // the next arrow key starts here, not at the mouse
                c->settled = true;
                if (now != c->picked_at && c->picked) c->picked(now);
            }
        } else if (c->kind == "dropdown" && code == CBN_SELCHANGE) {
            if (c->dropped || c->settled) return 0;  // only the highlight, or picked already
            InvalidateRect(c->wnd, nullptr, FALSE);
            if (c->picked) c->picked((int)SendMessageW(c->wnd, CB_GETCURSEL, 0, 0));
        } else if ((c->kind == "edit" || c->kind == "number" || c->kind == "area") && code == EN_CHANGE && c->typed) {
            c->typed(text_of(c->wnd));
        } else if ((c->kind == "radio" || c->kind == "card") && code == BN_CLICKED) {
            bool was = SendMessageW(c->wnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
            set_radio(c->wnd);
            if (!was && c->clicked) c->clicked();
        } else if ((c->kind == "button" || c->kind == "accent" || c->kind == "link" || c->kind == "close" ||
                    c->kind == "fold") &&
                   code == BN_CLICKED && c->clicked) {
            auto clicked = c->clicked;  // the info bar's may replace itself
            clicked();
        } else if (c->kind == "expander" && code == BN_CLICKED) {
            c->open = !c->open;
            for (auto& r : rows_)
                for (auto& rc : r.controls)
                    if (&rc == c)
                        SetWindowTextW(c->wnd, (text_of(r.label) + (c->open ? L", open" : L", closed")).c_str());
            InvalidateRect(c->wnd, nullptr, TRUE);
            arrange();  // its rows show or hide
        }
        return 0;
    }
    case WM_HSCROLL: {  // a slider moved
        Control* c = find((HWND)lp);
        if (!c || c->kind != "slider") return 0;
        int pos = (int)SendMessageW(c->wnd, TBM_GETPOS, 0, 0);
        SetWindowTextW(c->value, c->text(pos).c_str());
        if (c->picked) c->picked(pos);
        return 0;
    }
    case WM_NOTIFY: {
        auto* n = (NMHDR*)lp;
        if (n->code == TTN_GETDISPINFOW) {  // a shortened path's whole text
            auto* d = (NMTTDISPINFOW*)lp;
            static std::wstring tip;
            tip = text_of((HWND)n->idFrom);
            d->lpszText = tip.data();
            return 0;
        }
        if (n->code != NM_CUSTOMDRAW) return 0;
        Control* c = find(n->hwndFrom);
        if (c && c->kind == "toggle") return draw_toggle(*(NMCUSTOMDRAW*)lp);
        if (c && c->kind == "slider") return draw_slider(*(NMCUSTOMDRAW*)lp);
        if (c && c->kind == "radio") return draw_radio(*(NMCUSTOMDRAW*)lp);
        if (c && c->kind == "card") {
            NMCUSTOMDRAW draw = *(NMCUSTOMDRAW*)lp;
            if (draw.dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;
            draw_and_commit(draw.hdc, draw.rc, [&](HDC mem) {
                draw.hdc = mem;
                draw_card(draw, *c);
            });
            return CDRF_SKIPDEFAULT;
        }
        if (c && (c->kind == "accent" || c->kind == "button" || c->kind == "link" || c->kind == "close" ||
                  c->kind == "fold" || c->kind == "expander"))
            return draw_button(*(NMCUSTOMDRAW*)lp, *c);
        return CDRF_DODEFAULT;
    }
    case WM_MEASUREITEM: {  // sent while a drop-down is made, before find() knows it: by the DPI alone
        auto* m = (MEASUREITEMSTRUCT*)lp;
        if (m->CtlType != ODT_COMBOBOX) break;
        // The box (-1): a guess here, add_dropdown() makes it exact.
        m->itemHeight = m->itemID == (UINT)-1 ? px(CONTROL_H) - 6 : px(ITEM_H);
        return TRUE;
    }
    case WM_DRAWITEM: {
        auto* d = (DRAWITEMSTRUCT*)lp;
        if (d->CtlType == ODT_COMBOBOX) {
            if (d->itemState & ODS_COMBOBOXEDIT)
                InvalidateRect(d->hwndItem, nullptr, FALSE);  // the box: dropdown_proc paints all of it
            else
                draw_dropdown_item(*d);
            return TRUE;
        }
        Control* c = find(d->hwndItem);
        if (c && c->paint) {
            draw_and_commit(d->hDC, d->rcItem, [&](HDC mem) {
                FillRect(mem, &d->rcItem, surface_);
                c->paint(mem, d->rcItem, palette_);
            });
        }
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {  // labels, descriptions, units, sliders and toggles sit on a card
        HDC dc = (HDC)wp;
        HWND h = (HWND)lp;
        bool muted = false, bare = false;
        for (auto& r : rows_) {
            muted |= h == r.description;
            bare |= (h == r.label || h == r.description) && groups_[r.group].bare;
            // A row whose control is greyed out (it does nothing now): its label, value and unit too.
            if (std::any_of(r.controls.begin(), r.controls.end(), [](const Control& c) { return c.greyed; }))
                for (auto& c : r.controls) muted |= h == r.label || h == c.wnd || h == c.value;
        }
        if (h && (h == info_title_wnd_ || h == info_line_wnd_ || h == info_details_wnd_)) {  // on the bar's ground
            COLORREF fill = info_fill();
            if (!info_brush_ || info_brush_color_ != fill) {
                if (info_brush_) DeleteObject(info_brush_);
                info_brush_ = CreateSolidBrush(fill);
                info_brush_color_ = fill;
            }
            SetTextColor(dc, h == info_details_wnd_ ? palette_.muted : palette_.text);
            SetBkColor(dc, fill);
            return (LRESULT)info_brush_;
        }
        if (Control* c = find(h);
            c && (c->kind == "area" || ((c->kind == "edit" || c->kind == "number") && c->greyed))) {
            // A read-only text box, or a greyed-out one: still a field, its text grey when greyed out.
            SetTextColor(dc, c->kind == "area" ? palette_.text : palette_.muted);
            SetBkColor(dc, palette_.field);
            return (LRESULT)field_;
        }
        if (h == intro_ || bare) {  // on the page, not on a card (the intro, a line under a dialog's buttons)
            SetTextColor(dc, h == intro_ || muted ? palette_.muted : palette_.text);
            SetBkColor(dc, palette_.bg);
            return (LRESULT)bg_;
        }
        SetTextColor(dc, muted ? palette_.muted : palette_.text);
        SetBkColor(dc, palette_.surface);
        return (LRESULT)surface_;
    }
    case WM_CTLCOLORLISTBOX:  // a drop-down's open list
        SetBkColor((HDC)wp, palette_.surface);
        return (LRESULT)surface_;
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp, palette_.text);
        SetBkColor((HDC)wp, palette_.field);
        return (LRESULT)field_;
    case WM_CTLCOLORBTN:
        SetBkColor((HDC)wp, palette_.surface);
        return (LRESULT)surface_;
    case WM_ERASEBKGND:
        return 1;   // WM_PAINT fills it all
    case WM_PRINT:  // the settings window commits the page with its own header
        DefWindowProcW(wnd_, msg, wp, PRF_NONCLIENT);
        draw_window(wnd_, (HDC)wp, [this](HDC mem) { paint(mem); });
        redraw_all_ = false;
        return 0;
    case WM_SHOWWINDOW:
        if (wp) redraw_all();
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(wnd_, &ps);
        const bool all = redraw_all_;
        if (!all) draw_and_commit(dc, ps.rcPaint, [this](HDC mem) { paint(mem); });
        EndPaint(wnd_, &ps);
        if (all) commit_all();  // on its own DC, once this one is closed
        return 0;
    }
    case WM_LBUTTONDOWN: {  // a click on a radio card or a link row is a click on its control
        POINT at = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp) + scroll_};
        for (auto& r : rows_) {
            if (!r.shown || !PtInRect(&r.rect, at)) continue;
            for (auto& c : r.controls)
                if (c.kind == "radio" || c.kind == "link" || c.kind == "expander") {
                    SetFocus(c.wnd);
                    SendMessageW(c.wnd, BM_CLICK, 0, 0);
                    break;
                }
            break;
        }
        return 0;
    }
    case WM_SIZE:
        arrange();
        return 0;
    case WM_TIMER:
        if (wp != FLASH_TIMER) break;
        KillTimer(wnd_, FLASH_TIMER);
        flash_ = -1;
        InvalidateRect(wnd_, nullptr, TRUE);
        return 0;
    case WM_VSCROLL:
    case WM_MOUSEWHEEL: {
        SCROLLINFO si{sizeof si, SIF_ALL};
        GetScrollInfo(wnd_, SB_VERT, &si);
        int pos = scroll_, line = px(48);
        if (msg == WM_MOUSEWHEEL)
            pos -= GET_WHEEL_DELTA_WPARAM(wp) * line / WHEEL_DELTA;
        else
            switch (LOWORD(wp)) {
            case SB_LINEUP:
                pos -= line;
                break;
            case SB_LINEDOWN:
                pos += line;
                break;
            case SB_PAGEUP:
                pos -= (int)si.nPage;
                break;
            case SB_PAGEDOWN:
                pos += (int)si.nPage;
                break;
            case SB_THUMBTRACK:
                pos = si.nTrackPos;
                break;
            case SB_TOP:
                pos = 0;
                break;
            case SB_BOTTOM:
                pos = si.nMax;
                break;
            }
        if (pos != scroll_) {
            scroll_ = pos;
            arrange();  // clamps it
            // At once, in one picture: left to WM_PAINT, a moved drop-down could paint before the page under it (#362).
            if (IsWindowVisible(wnd_)) commit_all();
        }
        return 0;
    }
    }
    return DefWindowProcW(wnd_, msg, wp, lp);
}

void Page::redraw_all() {
    redraw_all_ = true;
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

void Page::commit_all() {
    redraw_all_ = false;
    commit_window(wnd_, [this](HDC mem) { paint(mem); });
}

void Page::paint(HDC dc) {
    RECT client;
    GetClientRect(wnd_, &client);
    FillRect(dc, &client, bg_);
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::Pen border(gp(palette_.border), 1);
    SetBkMode(dc, TRANSPARENT);
    if (info_ != Info::None) {  // a tinted card with a subtle edge and a colored icon (Windows 11's InfoBar, greta F4)
        COLORREF color = info_ == Info::Error     ? palette_.error
                         : info_ == Info::Warning ? palette_.warn
                                                  : palette_.accent;
        Gdiplus::RectF r((float)info_rect_.left, (float)(info_rect_.top - scroll_),
                         (float)(info_rect_.right - info_rect_.left - 1),
                         (float)(info_rect_.bottom - info_rect_.top - 1));
        Gdiplus::GraphicsPath path;
        rounded(r, (float)px(palette_.radius), path);  // the theme's corners
        Gdiplus::SolidBrush fill(gp(info_fill()));
        g.FillPath(&fill, &path);
        Gdiplus::Pen edge(gp(palette_.border), 1.0f);
        g.DrawPath(&edge, &path);
        // Info, warning, error: glyphs both icon fonts have (SPEC section 5b).
        wchar_t icon = info_ == Info::Error ? 0xEA39 : info_ == Info::Warning ? 0xE7BA : 0xE946;
        TEXTMETRICW tm{};  // the icon on the first line, the title's, at every scaling (greta)
        HGDIOBJ old = SelectObject(dc, info_title_.empty() ? fonts_.text : fonts_.heading);
        GetTextMetricsW(dc, &tm);
        RECT ir = {info_rect_.left + px(PAD), info_rect_.top - scroll_ + px(12), info_rect_.left + px(PAD + 20),
                   info_rect_.top - scroll_ + px(12) + tm.tmHeight};
        SetTextColor(dc, color);
        SelectObject(dc, fonts_.icons);
        DrawTextW(dc, &icon, 1, &ir, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        SelectObject(dc, fonts_.text);
        SelectObject(dc, old);
    }
    for (auto& group : groups_) {
        if (IsRectEmpty(&group.card)) continue;
        if (!group.heading.empty()) {
            RECT hr = group.heading_rect;
            OffsetRect(&hr, 0, -scroll_);
            SetTextColor(dc, palette_.text);
            HGDIOBJ old = SelectObject(dc, fonts_.heading);
            DrawTextW(dc, group.heading.c_str(), -1, &hr, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
            SelectObject(dc, old);
        }
        if (group.bare) continue;
        Gdiplus::RectF r((float)group.card.left, (float)(group.card.top - scroll_),
                         (float)(group.card.right - group.card.left - 1),
                         (float)(group.card.bottom - group.card.top - 1));
        Gdiplus::GraphicsPath path;
        rounded(r, (float)px(palette_.radius), path);  // the theme's corners
        Gdiplus::SolidBrush fill(gp(palette_.surface));
        g.FillPath(&fill, &path);
        g.DrawPath(&border, &path);
    }
    for (auto& r : rows_) {  // text boxes: a rounded field, its bottom line accent while focused (WinUI)
        if (!r.shown || IsRectEmpty(&groups_[r.group].card)) continue;
        for (auto& c : r.controls) {
            if (!boxed(c) || IsRectEmpty(&c.box)) continue;
            Gdiplus::RectF b((float)c.box.left, (float)(c.box.top - scroll_), (float)(c.box.right - c.box.left - 1),
                             (float)(c.box.bottom - c.box.top - 1));
            Gdiplus::GraphicsPath path;
            rounded(b, (float)px(4), path);
            Gdiplus::SolidBrush fill(gp(palette_.field));
            g.FillPath(&fill, &path);
            g.DrawPath(&border, &path);
            bool focused = GetFocus() == c.wnd;
            Gdiplus::SolidBrush line(gp(focused ? palette_.accent : palette_.muted));
            float lh = (float)px(focused ? 2 : 1);
            g.FillRectangle(&line, b.X + px(2), b.Y + b.Height - lh + 1, b.Width - px(4), lh);
        }
    }
    for (size_t i = 0; i + 1 < rows_.size(); ++i) {  // a line between rows of a card
        const Row& r = rows_[i];
        if (!r.shown || IsRectEmpty(&groups_[r.group].card)) continue;
        if (r.rect.bottom >= groups_[r.group].card.bottom || groups_[r.group].bare) continue;
        float y = (float)(r.rect.bottom - scroll_);
        g.DrawLine(&border, (float)r.rect.left + 1, y, (float)r.rect.right - 2, y);
    }
    if (!footnote_.empty()) {
        RECT f = footnote_rect_;
        OffsetRect(&f, 0, -scroll_);
        SetTextColor(dc, palette_.muted);
        HGDIOBJ old = SelectObject(dc, fonts_.small);
        DrawTextW(dc, footnote_.c_str(), -1, &f, DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, old);
    }
    HWND focus = GetFocus();
    if (const Row* r = link_row(focus); r && focus_cues(focus)) {  // around the whole row, as in Windows' Settings
        RECT f = ring_rect(*r);
        float w = (float)px(2);
        Gdiplus::RectF o((float)f.left + w / 2, (float)f.top + w / 2, (float)(f.right - f.left) - w - 1,
                         (float)(f.bottom - f.top) - w - 1);
        Gdiplus::GraphicsPath path;
        rounded(o, (float)px(palette_.radius), path);
        Gdiplus::Pen pen(gp(palette_.focus), w);
        g.DrawPath(&pen, &path);
    }
    if (flash_ >= 0 && flash_ < (int)rows_.size() && rows_[flash_].shown) {  // reveal(): the row's outline, once
        const RECT& f = rows_[flash_].rect;
        float w = (float)px(2);
        Gdiplus::RectF o((float)f.left + w / 2, (float)(f.top - scroll_) + w / 2, (float)(f.right - f.left) - w - 1,
                         (float)(f.bottom - f.top) - w - 1);
        Gdiplus::GraphicsPath path;
        rounded(o, (float)px(palette_.radius), path);
        Gdiplus::Pen pen(gp(palette_.accent), w);
        g.DrawPath(&pen, &path);
    }
}

/// A drop-down's item.
/// @param combo The drop-down.
/// @param i The item's place.
/// @return Its text, or "" if there's none.
static std::wstring item_text(HWND combo, int i) {
    int n = (int)SendMessageW(combo, CB_GETLBTEXTLEN, (WPARAM)i, 0);
    if (n < 0) return L"";
    std::wstring s((size_t)n, L'\0');
    SendMessageW(combo, CB_GETLBTEXT, (WPARAM)i, (LPARAM)s.data());
    return s.c_str();
}

LRESULT CALLBACK Page::dropdown_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    auto* self = (Page*)ref;
    Control* c = self->find(hwnd);  // nullptr until add_dropdown() added it
    switch (msg) {
    case WM_PAINT:
        if (c) {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            if (!self->moving_) draw_and_commit(dc, ps.rcPaint, [&](HDC mem) { self->paint_dropdown(*c, mem); });
            EndPaint(hwnd, &ps);
            return 0;
        }
        break;
    case WM_PRINTCLIENT:  // PrintWindow
        if (c) {
            self->paint_dropdown(*c, (HDC)wp);
            return 0;
        }
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    case WM_CHAR:
        if (c) {
            c->settled = false;
            c->escaped = c->dropped && msg == WM_KEYDOWN && wp == VK_ESCAPE;
        }
        break;
    case CB_SETCURSEL:  // from our side, also while the list is open: that's the pick then
        if (c) {
            // A page sets its choices again when anything changes: the same one leaves the open list's highlight alone.
            if (c->dropped && (int)wp == c->picked_at && DefSubclassProc(hwnd, CB_GETCURSEL, 0, 0) != CB_ERR)
                return (LRESULT)wp;
            c->settled = false;
            if (c->dropped) c->picked_at = (int)wp;
        }
        break;
    case WM_MOUSEMOVE:  // a combo box doesn't say when the mouse is over it
        if (c && !c->hot) {
            c->hot = true;
            TRACKMOUSEEVENT track{sizeof track, TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&track);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        break;
    case WM_MOUSEWHEEL:  // closed, it would pick the next item: the page scrolls instead
        if (!SendMessageW(hwnd, CB_GETDROPPEDSTATE, 0, 0)) return SendMessageW(self->wnd_, msg, wp, lp);
        break;
    case WM_MOUSELEAVE:
        if (c) {
            c->hot = false;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        break;
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, dropdown_proc, id);
        break;
    }
    // Set from our side, such as when the samples follow a slider: no box of its own on screen before ours.
    const bool filled = msg == CB_SETCURSEL || msg == CB_RESETCONTENT || msg == CB_ADDSTRING;
    if (filled) DefSubclassProc(hwnd, WM_SETREDRAW, FALSE, 0);
    LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
    if (filled) DefSubclassProc(hwnd, WM_SETREDRAW, TRUE, 0);
    switch (msg) {  // the combo box may draw its own frame for these, outside WM_PAINT: draw ours over it
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_ENABLE:
    case WM_UPDATEUISTATE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case CB_SETCURSEL:
    case CB_RESETCONTENT:
        InvalidateRect(hwnd, nullptr, FALSE);
        break;
    }
    return result;
}

int Page::picked_item(const Control& c) {
    return c.dropped ? c.picked_at : (int)SendMessageW(c.wnd, CB_GETCURSEL, 0, 0);
}

void Page::paint_dropdown(const Control& c, HDC dc) {
    RECT rc;
    GetClientRect(c.wnd, &rc);
    FillRect(dc, &rc, surface_);  // the card, around the corners
    const Palette& p = palette_;
    const bool hc = p.high_contrast, enabled = IsWindowEnabled(c.wnd);
    const bool pressed = SendMessageW(c.wnd, CB_GETDROPPEDSTATE, 0, 0) != 0;
    // Windows 11's field: faint sides, a darker bottom edge. Mixed from the theme's colors, so any theme gets them;
    // in high contrast, the system's colors only.
    COLORREF fill = p.field, side = p.border, bottom = p.border, ink = p.text, arrow = p.text;
    if (!hc) {
        if (!enabled || pressed)
            fill = mix(p.field, p.bg, 50);
        else if (c.hot)
            fill = mix(p.text, p.field, 4);
        side = mix(p.text, p.field, 10);
        bottom = enabled ? mix(p.text, p.field, 55) : side;  // what marks the box: at least 3:1 on the card
        ink = !enabled ? mix(p.text, p.field, 65) : pressed ? p.muted : p.text;  // disabled: still 4.5:1
        arrow = enabled ? p.muted : ink;
    } else if (!enabled) {
        ink = arrow = GetSysColor(COLOR_GRAYTEXT);
    }
    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);  // pixel centres at .5: the 1 px edges land on one row
        float w = (float)rc.right, h = (float)rc.bottom, radius = (float)px(4);
        Gdiplus::GraphicsPath path;
        rounded(Gdiplus::RectF(0.5f, 0.5f, w - 1, h - 1), radius, path);
        Gdiplus::SolidBrush brush(gp(fill));
        g.FillPath(&brush, &path);
        Gdiplus::Pen edge(gp(side), 1.0f);
        g.DrawPath(&edge, &path);
        Gdiplus::Pen line(gp(bottom), 1.0f);
        g.DrawLine(&line, radius, h - 0.5f, w - radius, h - 0.5f);
        if (GetFocus() == c.wnd && focus_cues(c.wnd)) {  // the kit's ring, as buttons: only after keyboard use
            Gdiplus::GraphicsPath ring;
            rounded(Gdiplus::RectF(1, 1, w - 2, h - 2), radius, ring);
            Gdiplus::Pen pen(gp(p.focus), (float)px(2));
            g.DrawPath(&pen, &ring);
        }
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, ink);
    HGDIOBJ old = SelectObject(dc, fonts_.text);
    std::wstring text = item_text(c.wnd, picked_item(c));
    RECT tr = {px(11), 0, rc.right - px(34), rc.bottom};
    DrawTextW(dc, text.c_str(), -1, &tr, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(dc, chevron_);
    SetTextColor(dc, arrow);
    const wchar_t chevron = 0xE70D;  // ChevronDown, in both icon fonts; nudged down while pressed
    RECT ar = {rc.right - px(23), pressed ? px(2) : 0, rc.right - px(11), rc.bottom + (pressed ? px(2) : 0)};
    DrawTextW(dc, &chevron, 1, &ar, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
    SelectObject(dc, old);
}

void Page::draw_dropdown_item(const DRAWITEMSTRUCT& d) {
    RECT rc = d.rcItem;
    FillRect(d.hDC, &rc, surface_);
    if ((int)d.itemID < 0) return;  // an empty list
    const Palette& p = palette_;
    Control* c = find(d.hwndItem);  // the combo box, not its list
    const bool picked = c && (int)d.itemID == c->picked_at, under = (d.itemState & ODS_SELECTED) != 0;
    const bool ring = under && c && focus_cues(c->wnd);  // where Enter picks, after keyboard use
    {
        Gdiplus::Graphics g(d.hDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        // A list box has no padding: each item's fill is inset instead.
        Gdiplus::RectF r((float)rc.left + px(4), (float)rc.top + px(2), (float)(rc.right - rc.left - px(8)),
                         (float)(rc.bottom - rc.top - px(4)));
        Gdiplus::GraphicsPath path;
        rounded(r, (float)px(4), path);
        if (p.high_contrast) {  // the pick in Highlight; the item under the mouse outlined
            Gdiplus::SolidBrush fill(gp(p.accent));
            Gdiplus::Pen edge(gp(p.text), 1.0f);
            if (picked)
                g.FillPath(&fill, &path);
            else if (under && !ring)
                g.DrawPath(&edge, &path);
        } else if (picked || under) {  // the item under the mouse lighter than the pick, so only one looks picked
            Gdiplus::SolidBrush fill(gp(mix(p.text, p.surface, picked ? 10 : 5)));
            g.FillPath(&fill, &path);
        }
        if (picked) {  // the accent bar, 3 x 16 px; clear of the ring
            Gdiplus::GraphicsPath bar;
            rounded(Gdiplus::RectF(r.X + (float)(ring ? px(4) : 0), (r.Y * 2 + r.Height) / 2 - px(8), (float)px(3),
                                   (float)px(16)),
                    px(3) / 2.f, bar);
            Gdiplus::SolidBrush brush(gp(p.high_contrast ? p.accent_text : p.accent));
            g.FillPath(&brush, &bar);
        }
        if (ring) {
            const float w = (float)px(2);
            Gdiplus::GraphicsPath edge;
            rounded(Gdiplus::RectF(r.X + w / 2, r.Y + w / 2, r.Width - w, r.Height - w), (float)px(4) - w / 2, edge);
            Gdiplus::Pen pen(gp(p.high_contrast && picked ? p.accent_text : p.text), w);
            g.DrawPath(&pen, &edge);
        }
    }
    SetBkMode(d.hDC, TRANSPARENT);
    SetTextColor(d.hDC, p.high_contrast && picked ? p.accent_text : p.text);
    HGDIOBJ old = SelectObject(d.hDC, fonts_.text);
    std::wstring text = item_text(d.hwndItem, (int)d.itemID);
    RECT tr = {rc.left + px(18), rc.top, rc.right - px(15), rc.bottom};
    DrawTextW(d.hDC, text.c_str(), -1, &tr, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(d.hDC, old);
}

std::string Page::dropdown_state(const std::string& label) {
    for (auto& r : rows_) {
        if (!r.shown || _stricmp(narrow(text_of(r.label)).c_str(), label.c_str()) != 0) continue;
        for (auto& c : r.controls) {
            if (c.kind != "dropdown") continue;
            RECT wr;
            GetWindowRect(c.wnd, &wr);
            auto at100 = [](int v) { return std::to_string((v * 100 + px(100) / 2) / px(100)); };
            LONG style = GetWindowLongW(c.wnd, GWL_STYLE);
            bool drawn = (style & CBS_OWNERDRAWFIXED) && (style & CBS_HASSTRINGS);
            return "box=" + at100(wr.bottom - wr.top) +
                   " item=" + at100((int)SendMessageW(c.wnd, CB_GETITEMHEIGHT, 0, 0)) +
                   " visible=" + std::to_string(SendMessageW(c.wnd, CB_GETMINVISIBLE, 0, 0)) +
                   (drawn ? " owner-drawn" : " native") + " picked=" + narrow(item_text(c.wnd, picked_item(c)));
        }
    }
    return "";
}

LRESULT Page::draw_toggle(NMCUSTOMDRAW& draw) {
    if (draw.dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;
    HDC dc = draw.hdc;
    RECT rc = draw.rc;
    FillRect(dc, &rc, surface_);
    bool on = SendMessageW(draw.hdr.hwndFrom, BM_GETCHECK, 0, 0) == BST_CHECKED;
    bool hot = draw.uItemState & CDIS_HOT;
    const bool enabled = IsWindowEnabled(draw.hdr.hwndFrom);
    // The switch: 40 x 20 at the right; "On"/"Off" before it.
    int sw = px(40), sh = px(20);
    Gdiplus::RectF track((float)(rc.right - sw - px(2)), (float)((rc.top + rc.bottom - sh) / 2), (float)sw, (float)sh);
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::GraphicsPath path;
    rounded(track, sh / 2.f, path);
    float knob = sh - px(hot ? 8 : 10);
    float kx = on ? track.X + track.Width - sh / 2.f - knob / 2 : track.X + sh / 2.f - knob / 2;
    float ky = track.Y + (sh - knob) / 2;
    if (on) {
        Gdiplus::SolidBrush fill(gp(enabled ? palette_.accent : palette_.muted));  // greyed out: no accent
        g.FillPath(&fill, &path);
        Gdiplus::SolidBrush dot(gp(enabled ? palette_.accent_text : palette_.field));
        g.FillEllipse(&dot, kx, ky, knob, knob);
    } else {
        Gdiplus::Pen edge(gp(palette_.muted), (float)px(1));
        g.DrawPath(&edge, &path);
        Gdiplus::SolidBrush dot(gp(palette_.muted));
        g.FillEllipse(&dot, kx, ky, knob, knob);
    }
    if ((draw.uItemState & CDIS_FOCUS) && focus_cues(draw.hdr.hwndFrom)) {  // 2 px ring, 2 px gap
        Gdiplus::RectF ring(track.X - px(4), track.Y - px(4), track.Width + px(8), track.Height + px(8));
        Gdiplus::GraphicsPath rp;
        rounded(ring, ring.Height / 2, rp);
        Gdiplus::Pen pen(gp(palette_.focus), (float)px(2));
        g.DrawPath(&pen, &rp);
    }
    RECT tr = {rc.left, rc.top, (LONG)track.X - px(12), rc.bottom};
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, enabled ? palette_.text : palette_.muted);
    HGDIOBJ old = SelectObject(dc, fonts_.text);
    DrawTextW(dc, on ? L"On" : L"Off", -1, &tr, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_NOPREFIX);
    SelectObject(dc, old);
    return CDRF_SKIPDEFAULT;
}

LRESULT Page::draw_slider(NMCUSTOMDRAW& draw) {
    if (draw.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
    if (draw.dwDrawStage != CDDS_ITEMPREPAINT) return CDRF_DODEFAULT;
    HWND slider = draw.hdr.hwndFrom;
    RECT thumb;
    SendMessageW(slider, TBM_GETTHUMBRECT, 0, (LPARAM)&thumb);
    Gdiplus::Graphics g(draw.hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    float cx = (thumb.left + thumb.right) / 2.f, cy = (thumb.top + thumb.bottom) / 2.f;
    if (draw.dwItemSpec == TBCD_CHANNEL) {  // a 4 px line, accent up to the thumb
        RECT client;
        GetClientRect(slider, &client);
        FillRect(draw.hdc, &client, surface_);
        float y = cy - px(2), left = (float)draw.rc.left, right = (float)draw.rc.right;
        Gdiplus::SolidBrush done(gp(IsWindowEnabled(slider) ? palette_.accent : palette_.muted)),
            rest(gp(palette_.muted));
        g.FillRectangle(&rest, cx, y, right - cx, (float)px(4));
        g.FillRectangle(&done, left, y, cx - left, (float)px(4));
        return CDRF_SKIPDEFAULT;
    }
    if (draw.dwItemSpec == TBCD_THUMB) {  // a ring with an accent dot
        float d = (float)px(20), inner = (float)px((draw.uItemState & CDIS_HOT) ? 12 : 10);
        Gdiplus::SolidBrush outer(gp(palette_.field)),
            dot(gp(IsWindowEnabled(slider) ? palette_.accent : palette_.muted));
        Gdiplus::Pen edge(gp(palette_.border), 1);
        g.FillEllipse(&outer, cx - d / 2, cy - d / 2, d, d);
        g.DrawEllipse(&edge, cx - d / 2, cy - d / 2, d, d);
        g.FillEllipse(&dot, cx - inner / 2, cy - inner / 2, inner, inner);
        if ((draw.uItemState & CDIS_FOCUS) && focus_cues(slider)) {
            Gdiplus::Pen pen(gp(palette_.focus), (float)px(2));
            g.DrawEllipse(&pen, cx - d / 2 - px(3), cy - d / 2 - px(3), d + px(6), d + px(6));
        }
        return CDRF_SKIPDEFAULT;
    }
    return CDRF_SKIPDEFAULT;  // no tick marks
}

void Page::set_row_image(RowId row, HICON icon) {
    Row& r = rows_[row];
    if (!r.icon)
        r.icon = make(L"STATIC", L"", SS_ICON | SS_CENTERIMAGE);
    else
        SetWindowLongPtrW(r.icon, GWL_STYLE,
                          (GetWindowLongPtrW(r.icon, GWL_STYLE) & ~SS_TYPEMASK) | SS_ICON | SS_CENTERIMAGE);
    SendMessageW(r.icon, STM_SETICON, (WPARAM)icon, 0);
    arrange();
}

void Page::intro(const std::wstring& text) {
    if (!intro_)
        intro_ = make(L"STATIC", text, SS_LEFT | SS_NOPREFIX);
    else
        SetWindowTextW(intro_, text.c_str());
    arrange();
}

HWND Page::block(int height, const std::wstring& name, std::function<void(HDC, const RECT&, const Palette&)> paint) {
    group(L"");
    groups_.back().bare = true;
    return block_row(height, name, std::move(paint));
}

HWND Page::block_row(int height, const std::wstring& name, std::function<void(HDC, const RECT&, const Palette&)> paint,
                     RowId* row_id) {
    RowId r = row(L"", L"");
    if (row_id) *row_id = r;
    Control c;
    c.wnd = make(L"STATIC", name, SS_OWNERDRAW);  // its window text names it for screen readers
    c.kind = "block";
    c.height = px(height);
    c.paint = std::move(paint);
    return add(r, std::move(c));
}

std::vector<HWND> Page::add_cards(const std::wstring& heading, const std::vector<std::wstring>& names, int selected,
                                  std::function<void(int, HDC, const RECT&, const Palette&)> paint,
                                  std::function<void(int)> chosen) {
    group(heading);
    groups_.back().bare = true;
    RowId r = row(L"", L"");
    auto shared = std::make_shared<std::function<void(int, HDC, const RECT&, const Palette&)>>(std::move(paint));
    std::vector<HWND> out;
    for (size_t i = 0; i < names.size(); ++i) {
        Control c;
        // Radio buttons, custom-drawn as cards: the first starts the set, so arrow keys move inside it.
        c.wnd = make(L"BUTTON", names[i], WS_TABSTOP | BS_RADIOBUTTON | (i == 0 ? WS_GROUP : 0));
        SendMessageW(c.wnd, BM_SETCHECK, (int)i == selected ? BST_CHECKED : BST_UNCHECKED, 0);
        c.kind = "card";
        int at = (int)i;
        c.paint = [shared, at](HDC dc, const RECT& rc, const Palette& p) { (*shared)(at, dc, rc, p); };
        c.clicked = [chosen, at] {
            if (chosen) chosen(at);
        };
        out.push_back(add(r, std::move(c)));
    }
    return out;
}

void Page::show_card(HWND card, bool shown) {
    Control* c = find(card);
    if (!shown && c && SendMessageW(card, BM_GETCHECK, 0, 0) == BST_CHECKED) return;  // none would be picked
    if (c && c->hidden == shown) {
        c->hidden = !shown;
        arrange();
    }
}

int Page::special_height(const Row& r, int width) const {
    if (r.controls.empty()) return 0;
    if (r.controls[0].kind == "block") return r.controls[0].height;
    if (r.controls[0].kind != "card") return 0;
    int n = 0;
    for (auto& c : r.controls) n += !c.hidden;
    int per = std::clamp(width / px(CARD_MIN_W + CARD_GAP), 1, std::max(n, 1));
    int lines = std::max((n + per - 1) / per, 1);
    return lines * px(CARD_H) + (lines - 1) * px(CARD_GAP);
}

LRESULT Page::draw_card(NMCUSTOMDRAW& draw, const Control& c) {
    if (draw.dwDrawStage != CDDS_PREPAINT) return CDRF_DODEFAULT;
    RECT rc = draw.rc;
    FillRect(draw.hdc, &rc, bg_);
    bool picked = SendMessageW(c.wnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
    {
        Gdiplus::Graphics g(draw.hdc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        float edge = (float)px(picked ? 2 : 1);
        Gdiplus::RectF r((float)rc.left + edge / 2, (float)rc.top + edge / 2, (float)(rc.right - rc.left) - edge - 1,
                         (float)(rc.bottom - rc.top) - edge - 1);
        Gdiplus::GraphicsPath path;
        rounded(r, (float)px(palette_.radius), path);
        Gdiplus::SolidBrush fill(gp(palette_.surface));
        g.FillPath(&fill, &path);
        Gdiplus::Pen pen(gp(picked ? palette_.accent : palette_.border), edge);
        g.DrawPath(&pen, &path);
        if (draw.uItemState & CDIS_FOCUS && focus_cues(c.wnd)) {
            float out = (float)px(3);  // the focus ring, outside the card
            Gdiplus::RectF f(r.X - out, r.Y - out, r.Width + 2 * out, r.Height + 2 * out);
            Gdiplus::GraphicsPath ring;
            rounded(f, (float)px(palette_.radius) + out, ring);
            Gdiplus::Pen focus(gp(palette_.focus), (float)px(2));
            g.DrawPath(&focus, &ring);
        }
    }
    RECT sample = {rc.left + px(10), rc.top + px(10), rc.right - px(10), rc.top + px(66)};  // #54: 56 px, 10 px in
    if (c.paint) c.paint(draw.hdc, sample, palette_);
    RECT name = {rc.left + px(6), rc.top + px(74), rc.right - px(6), rc.bottom - px(10)};
    SetBkMode(draw.hdc, TRANSPARENT);
    SetTextColor(draw.hdc, palette_.text);
    HGDIOBJ old = SelectObject(draw.hdc, fonts_.text);
    std::wstring text = text_of(c.wnd);
    DrawTextW(draw.hdc, text.c_str(), -1, &name,
              DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(draw.hdc, old);
    return CDRF_SKIPDEFAULT;
}

}  // namespace rty::app
