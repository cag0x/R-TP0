#include "rty/app/find_box.h"
#include <objidl.h>  // before gdiplus.h: it needs PROPID
#include <gdiplus.h>
#include <commctrl.h>
#include <algorithm>

namespace rty::app {

namespace {

const int SHADOW = 8;  ///< the list's shadow, around its card (pixels at 100 %)
const int ITEM = 52;   ///< a hit's height: its name over its place

/// A COLORREF as a GDI+ color.
/// @param c The color.
/// @param alpha Its opacity.
/// @return It.
Gdiplus::Color gp(COLORREF c, BYTE alpha = 255) {
    return Gdiplus::Color(alpha, GetRValue(c), GetGValue(c), GetBValue(c));
}

/// A rounded rectangle as a path.
/// @param r The rectangle.
/// @param radius Its corners; 0 for square ones (Windows 10).
/// @param path Gets it.
void rounded(const Gdiplus::RectF& r, float radius, Gdiplus::GraphicsPath& path) {
    float d = std::min(2 * radius, std::min(r.Width, r.Height));
    if (d <= 0) {
        path.AddRectangle(r);
        return;
    }
    path.AddArc(r.X, r.Y, d, d, 180, 90);
    path.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
    path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
    path.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
    path.CloseFigure();
}

/// A window's text.
/// @param wnd The window.
/// @return Its text.
std::wstring text_of(HWND wnd) {
    std::wstring s((size_t)GetWindowTextLengthW(wnd), L'\0');
    GetWindowTextW(wnd, s.data(), (int)s.size() + 1);
    return s;
}

}  // namespace

FindBox::FindBox(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette)
    : fonts_(fonts), palette_(palette) {
    WNDCLASSW wc{};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_IBEAM);
    wc.lpfnWndProc = field_proc;
    wc.lpszClassName = L"rty-find-field";
    RegisterClassW(&wc);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = panel_proc;
    wc.lpszClassName = L"rty-find-list";
    RegisterClassW(&wc);

    field_ = CreateWindowExW(WS_EX_CONTROLPARENT, L"rty-find-field", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0,
                             0, 0, parent, nullptr, inst, this);
    const wchar_t* const name = L"Find a setting";  // its hint and, for screen readers, its name
    // A screen reader names a text box by the static just before it: one with no size, so nothing shows.
    CreateWindowExW(0, L"STATIC", name, WS_CHILD | WS_VISIBLE | SS_NOPREFIX, 0, 0, 0, 0, field_, nullptr, inst,
                    nullptr);
    edit_ = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 0, 0, field_,
                            nullptr, inst, nullptr);
    SendMessageW(edit_, WM_SETFONT, (WPARAM)fonts_.text, FALSE);
    set_hint(edit_, name, palette_);
    SetWindowTextW(field_, name);

    list_panel_ = CreateWindowExW(0, L"rty-find-list", L"Settings found", WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                                  0, 0, 0, 0, parent, nullptr, inst, this);
    list_ =
        CreateWindowExW(0, L"LISTBOX", L"Settings found",
                        WS_CHILD | WS_VISIBLE | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                        0, 0, 0, 0, list_panel_, nullptr, inst, nullptr);
    SendMessageW(list_, LB_SETITEMHEIGHT, 0, px(ITEM));
    // The box comes first in the tab order; the list paints over the navigation.
    SetWindowPos(field_, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    set_palette(palette);
}

void FindBox::place(int x, int y, int width, int bottom) {
    MoveWindow(field_, x, y, width, height(), TRUE);
    MoveWindow(edit_, px(10), (height() - px(20)) / 2, width - px(44), px(20), TRUE);
    bottom_ = bottom;
    place_list();
}

void FindBox::set_palette(const Palette& palette) {
    palette_ = palette;
    if (field_brush_) DeleteObject(field_brush_);
    field_brush_ = CreateSolidBrush(palette_.field);
    InvalidateRect(field_, nullptr, TRUE);
    InvalidateRect(edit_, nullptr, TRUE);
    InvalidateRect(list_panel_, nullptr, TRUE);
}

bool FindBox::key(const MSG& msg, bool ctrl) {
    if (msg.message != WM_KEYDOWN) return false;
    if (ctrl && (msg.wParam == 'F' || msg.wParam == 'E')) {
        focus();
        return true;
    }
    if (msg.hwnd != edit_) return false;
    int n = (int)hits_.size(), at = chosen();
    switch (msg.wParam) {
    case VK_DOWN:
    case VK_UP:
        if (n)  // from nothing chosen (right after typing): Down the first hit, Up the last (#206)
            SendMessageW(list_, LB_SETCURSEL, msg.wParam == VK_DOWN ? (at + 1) % n : (at <= 0 ? n : at) - 1, 0);
        return true;
    case VK_RETURN:
        if (n) open(at >= 0 ? at : 0);
        return true;
    case VK_ESCAPE:
        if (GetWindowTextLengthW(edit_))
            set_text(L"");
        else
            SetFocus(GetNextDlgTabItem(GetParent(field_), edit_, FALSE));  // back: the next control, the navigation
        return true;
    default:
        return false;
    }
}

void FindBox::focus() {
    SetFocus(edit_);
    SendMessageW(edit_, EM_SETSEL, 0, -1);
}

void FindBox::set_text(const std::wstring& text) {
    SetWindowTextW(edit_, text.c_str());  // EN_CHANGE searches
    SendMessageW(edit_, EM_SETSEL, (WPARAM)text.size(), (LPARAM)text.size());
    refresh();
}

std::wstring FindBox::footer() const { return dropped() ? line() : L""; }

std::wstring FindBox::line() const {
    if (hits_.empty()) return L"No settings match \"" + typed_ + L"\". Try a shorter word, like \"sound\" or \"size\".";
    return std::to_wstring(hits_.size()) + (hits_.size() == 1 ? L" setting" : L" settings") +
           L" · ↑↓ choose · Enter opens · Esc clears";
}

int FindBox::chosen() const {
    int at = (int)SendMessageW(list_, LB_GETCURSEL, 0, 0);
    return at >= 0 && at < (int)hits_.size() ? at : -1;
}

bool FindBox::open(int n) {
    if (n < 0 || n >= (int)hits_.size()) return false;
    find::Item item = found_in_[hits_[(size_t)n].item];
    set_text(L"");
    if (on_open) on_open(item);
    return true;
}

void FindBox::refresh() {
    std::wstring typed = text_of(edit_);
    if (typed == typed_ && (typed.empty() || dropped())) return;
    typed_ = typed;
    found_in_ = items ? items() : std::vector<find::Item>{};
    hits_ = find::search(found_in_, typed);
    SendMessageW(list_, WM_SETREDRAW, FALSE, 0);
    SendMessageW(list_, LB_RESETCONTENT, 0, 0);
    for (auto& h : hits_)  // the strings screen readers read: the name, then where it is
        SendMessageW(list_, LB_ADDSTRING, 0, (LPARAM)(h.name + L", " + h.place).c_str());
    SendMessageW(list_, WM_SETREDRAW, TRUE, 0);
    // Two letters at least; an empty box closes the list (no list of everything).
    size_t letters = 0;
    for (wchar_t c : typed) letters += !iswspace(c);
    ShowWindow(list_, hits_.empty() ? SW_HIDE : SW_SHOWNA);
    place_list();
    ShowWindow(list_panel_, letters >= 2 ? SW_SHOWNA : SW_HIDE);
    InvalidateRect(list_panel_, nullptr, TRUE);
}

void FindBox::place_list() {
    RECT box;
    GetWindowRect(field_, &box);
    MapWindowPoints(nullptr, GetParent(field_), (POINT*)&box, 2);
    const int width = box.right - box.left, m = px(SHADOW);
    int footer_h;
    {  // the line under the hits, wrapped
        HDC dc = GetDC(list_panel_);
        HGDIOBJ old = SelectObject(dc, fonts_.small);
        RECT r = {0, 0, width - px(24), 0};
        std::wstring t = line();
        DrawTextW(dc, t.c_str(), -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, old);
        ReleaseDC(list_panel_, dc);
        footer_h = r.bottom + px(24);
    }
    int list_h = (int)hits_.size() * px(ITEM);
    int h = std::min(px(4) + list_h + footer_h, std::max(px(60), bottom_ - (int)box.bottom - px(4) - m));
    SetWindowPos(list_panel_, HWND_TOP, box.left - m, box.bottom + px(4), width + 2 * m, h + m, SWP_NOACTIVATE);
    MoveWindow(list_, m + px(4), px(4), width - px(8), std::max(0, std::min(list_h, h - footer_h - px(4))), TRUE);
}

void FindBox::draw_hit(const DRAWITEMSTRUCT& d) const {
    if (d.itemID >= hits_.size()) return;
    const find::Hit& h = hits_[d.itemID];
    RECT rc = d.rcItem;
    HBRUSH surface = CreateSolidBrush(palette_.surface);
    FillRect(d.hDC, &rc, surface);
    DeleteObject(surface);
    bool on = d.itemState & ODS_SELECTED;
    if (on) {  // the chosen hit: a tint and the accent bar, as the navigation's selected row
        Gdiplus::Graphics g(d.hDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::GraphicsPath path;
        rounded(Gdiplus::RectF((float)rc.left, (float)rc.top + 1, (float)(rc.right - rc.left) - 1,
                               (float)(rc.bottom - rc.top) - 2),
                (float)px(4) * (palette_.radius > 0), path);
        Gdiplus::SolidBrush tint(gp(palette_.selected));
        g.FillPath(&tint, &path);
        Gdiplus::SolidBrush bar(gp(palette_.accent));
        float bh = (float)px(20);
        g.FillRectangle(&bar, (float)rc.left, (float)(rc.top + rc.bottom) / 2 - bh / 2, (float)px(3), bh);
    }
    SetBkMode(d.hDC, TRANSPARENT);
    RECT name = {rc.left + px(12), rc.top + px(7), rc.right - px(8), rc.top + px(28)};
    RECT place = {rc.left + px(12), rc.top + px(28), rc.right - px(8), rc.bottom - px(5)};
    HGDIOBJ old = SelectObject(d.hDC, fonts_.heading);
    SetTextColor(d.hDC, palette_.text);
    DrawTextW(d.hDC, h.name.c_str(), -1, &name, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(d.hDC, fonts_.small);
    SetTextColor(d.hDC, palette_.muted);
    std::wstring where = find::shorten(h.place, [&](const std::wstring& t) {
        SIZE size{};
        GetTextExtentPoint32W(d.hDC, t.c_str(), (int)t.size(), &size);
        return size.cx <= place.right - place.left;
    });
    DrawTextW(d.hDC, where.c_str(), -1, &place, DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(d.hDC, old);
}

LRESULT CALLBACK FindBox::field_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    auto* self = (FindBox*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!self) return DefWindowProcW(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_COMMAND:
        if (HIWORD(wp) == EN_CHANGE) self->refresh();
        if (HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS) InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp, self->palette_.text);
        SetBkColor((HDC)wp, self->palette_.field);
        return (LRESULT)self->field_brush_;
    case WM_LBUTTONDOWN:  // the field's padding and magnifier put the keyboard in the box too
        self->focus();
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {  // a rounded field, its bottom line accent while focused (WinUI), the magnifier at its right
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        const Palette& p = self->palette_;
        HBRUSH bg = CreateSolidBrush(p.bg);
        FillRect(dc, &rc, bg);
        DeleteObject(bg);
        {
            Gdiplus::Graphics g(dc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::GraphicsPath path;
            float radius = p.radius > 0 ? (float)px(4) : 0;
            rounded(Gdiplus::RectF(0.5f, 0.5f, (float)rc.right - 1, (float)rc.bottom - 1), radius, path);
            Gdiplus::SolidBrush fill(gp(p.field));
            g.FillPath(&fill, &path);
            Gdiplus::Pen edge(gp(p.border), 1);
            g.DrawPath(&edge, &path);
            bool focused = GetFocus() == self->edit_;
            Gdiplus::Pen line(gp(focused ? p.accent : p.muted), (float)px(focused ? 2 : 1));
            float y = (float)rc.bottom - (float)px(focused ? 2 : 1) / 2 - 0.5f;
            g.DrawLine(&line, radius, y, (float)rc.right - radius, y);
        }
        RECT icon = {rc.right - px(32), 0, rc.right - px(8), rc.bottom};
        wchar_t magnifier = 0xE721;
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, p.muted);
        HGDIOBJ old = SelectObject(dc, self->fonts_.icons);
        DrawTextW(dc, &magnifier, 1, &icon, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_NOPREFIX);
        SelectObject(dc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK FindBox::panel_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    auto* self = (FindBox*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!self) return DefWindowProcW(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_DRAWITEM:
        self->draw_hit(*(const DRAWITEMSTRUCT*)lp);
        return TRUE;
    case WM_COMMAND:  // a click on a hit opens it (the keyboard stays in the box, so only the mouse selects here)
        if ((HWND)lp == self->list_ && HIWORD(wp) == LBN_SELCHANGE) self->open(self->chosen());
        return 0;
    case WM_CTLCOLORLISTBOX: {
        static HBRUSH brush = nullptr;
        static COLORREF color = 0;
        if (!brush || color != self->palette_.surface) {
            if (brush) DeleteObject(brush);
            brush = CreateSolidBrush(color = self->palette_.surface);
        }
        return (LRESULT)brush;
    }
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {  // the card with its soft shadow (over the navigation), and the footer line
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        const Palette& p = self->palette_;
        const int m = px(SHADOW);
        HBRUSH bg = CreateSolidBrush(p.bg);
        FillRect(dc, &rc, bg);
        DeleteObject(bg);
        Gdiplus::RectF card((float)m, 0, (float)(rc.right - 2 * m) - 1, (float)(rc.bottom - m) - 1);
        float radius = (float)px(p.radius);
        {
            Gdiplus::Graphics g(dc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            if (!p.high_contrast)
                for (int k = m; k > 0; k -= std::max(1, m / 8)) {  // rings fading out, a little lower than the card
                    Gdiplus::GraphicsPath ring;
                    rounded(Gdiplus::RectF(card.X - (float)k / 2, card.Y + (float)k / 3, card.Width + (float)k,
                                           card.Height + (float)k / 2),
                            radius + (float)k / 2, ring);
                    Gdiplus::SolidBrush shade(Gdiplus::Color((BYTE)(p.dark ? 22 : 9), 0, 0, 0));
                    g.FillPath(&shade, &ring);
                }
            Gdiplus::GraphicsPath path;
            rounded(card, radius, path);
            Gdiplus::SolidBrush fill(gp(p.surface));
            g.FillPath(&fill, &path);
            Gdiplus::Pen edge(gp(p.border), 1);
            g.DrawPath(&edge, &path);
            if (!self->hits_.empty()) {
                RECT list;
                GetWindowRect(self->list_, &list);
                MapWindowPoints(nullptr, hwnd, (POINT*)&list, 2);
                float y = (float)list.bottom + (float)px(4);
                g.DrawLine(&edge, card.X + (float)px(8), y, card.X + card.Width - (float)px(8), y);
            }
        }
        RECT list{};
        if (!self->hits_.empty()) {
            GetWindowRect(self->list_, &list);
            MapWindowPoints(nullptr, hwnd, (POINT*)&list, 2);
        }
        RECT text = {m + px(12), self->hits_.empty() ? px(12) : list.bottom + px(12), rc.right - m - px(12),
                     rc.bottom - m - px(6)};
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, self->hits_.empty() ? p.text : p.muted);
        HGDIOBJ old = SelectObject(dc, self->fonts_.small);
        std::wstring footer = self->footer();
        DrawTextW(dc, footer.c_str(), -1, &text, DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(dc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

}  // namespace rty::app
