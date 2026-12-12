/// @file
/// Implementation of rty/app/plugin_page.h.
/// @ingroup app
#include "rty/app/plugin_page.h"
#include <algorithm>
#include <commctrl.h>
#include <uxtheme.h>
#include "rty/app/shell.h"
#include "rty/core/hotkey.h"
#include "rty/core/utf8.h"
#include "rty/plugins/fields.h"

namespace rty::app {

using plugins::Field;

/// Whether a field is drawn as a drop-down: a Choice, or an Int with named steps.
/// @param f The field.
/// @return True for a drop-down.
static bool is_combo(const Field& f) {
    return f.type == Field::Type::Choice || (f.type == Field::Type::Int && !f.choices.empty());
}
/// Whether a field is drawn as a text box: Text, and for now Folder and File (their Open/Change buttons come with the
/// new pages, #79).
/// @param f The field.
/// @return True for a text box.
static bool is_text(const Field& f) {
    return f.type == Field::Type::Text || f.type == Field::Type::Folder || f.type == Field::Type::File;
}
/// What a drop-down shows for a field's choice.
/// @param f The field.
/// @param i The choice's place.
/// @return Its label, or the value itself.
static std::wstring choice_text(const Field& f, size_t i) {
    return widen(i < f.choice_labels.size() ? f.choice_labels[i] : f.choices[i]);
}

PluginPage::PluginPage(HINSTANCE inst, HWND parent, HFONT font, const std::string& plugin,
                       const plugins::SettingsPage& page, PickColor pick_color, const logging::Logger& parent_log)
    : log_(plugin, parent_log), plugin_(plugin), page_(page), pick_color_(std::move(pick_color)) {
    const int row_h = px(36), x0 = px(16), y0 = px(16);
    wnd_ = CreateWindowExW(WS_EX_CONTROLPARENT, L"rty-settings-page", L"", WS_CHILD | WS_VSCROLL, 0, 0, 0, 0, parent,
                           nullptr, inst, nullptr);
    SetWindowLongPtrW(wnd_, GWLP_USERDATA, (LONG_PTR)this);  // the page proc passes scrolling here
    auto make = [&](DWORD ex, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h) {
        // Labels and the arrows beside a number aren't stops of the Tab key; every control is.
        DWORD tab = cls == std::wstring(L"STATIC") || cls == std::wstring(UPDOWN_CLASSW) ? 0 : WS_TABSTOP;
        HWND hw = CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | tab | style, x, y, w, h, wnd_, nullptr, inst,
                                  nullptr);
        SendMessageW(hw, WM_SETFONT, (WPARAM)font, FALSE);
        return hw;
    };

    // The label column fits the longest label, so none is cut off.
    label_w_ = px(170);
    HDC dc = GetDC(wnd_);
    HGDIOBJ old = SelectObject(dc, font);
    for (auto& f : page_.fields) {
        std::wstring text = widen(f.label);
        SIZE size{};
        GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &size);
        label_w_ = std::max(label_w_, (int)size.cx + px(16));
    }
    SelectObject(dc, old);
    ReleaseDC(wnd_, dc);
    tooltip_ = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0,
                               0, 0, wnd_, nullptr, inst, nullptr);
    SendMessageW(tooltip_, TTM_SETMAXTIPWIDTH, 0, 400);
    rows_.reserve(page_.fields.size());
    for (size_t i = 0; i < page_.fields.size(); ++i) {
        const Field& f = page_.fields[i];
        int x = x0 + label_w_, y = y0 + (int)i * row_h;
        Row row{&f};
        // SS_NOTIFY: a static control gets its tooltip only if it takes mouse messages.
        row.label = make(0, L"STATIC", widen(f.label).c_str(), SS_CENTERIMAGE | SS_NOTIFY, x0, y, label_w_, px(24));
        if (is_combo(f)) {
            row.control = make(0, WC_COMBOBOXW, L"", WS_VSCROLL | CBS_DROPDOWNLIST, x, y, px(260), px(300));
            for (size_t c = 0; c < f.choices.size(); ++c)
                SendMessageW(row.control, CB_ADDSTRING, 0, (LPARAM)choice_text(f, c).c_str());
        } else
            switch (f.type) {
            case Field::Type::Text:
            case Field::Type::Folder:
            case Field::Type::File:
                row.control = make(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, x, y, px(260), px(24));
                break;
            case Field::Type::Int:
                row.control = make(WS_EX_CLIENTEDGE, L"EDIT", L"", f.min >= 0 ? ES_NUMBER : 0, x, y, px(90), px(24));
                row.extra = make(0, UPDOWN_CLASSW, nullptr,
                                 UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS, 0, 0, 0, 0);
                SendMessageW(row.extra, UDM_SETBUDDY, (WPARAM)row.control, 0);
                SendMessageW(row.extra, UDM_SETRANGE32, f.min, f.max);
                if (!f.unit.empty())
                    row.unit = make(0, L"STATIC", widen(f.unit).c_str(), SS_CENTERIMAGE, x, y, px(60), px(24));
                break;
            case Field::Type::Bool:  // its text, cut off by its width, names it for screen readers (see below)
                row.control = make(0, L"BUTTON", widen(f.label).c_str(), BS_AUTOCHECKBOX, x, y, check_width(), px(24));
                break;
            case Field::Type::Choice:  // drawn above
                break;
            case Field::Type::Color:
                row.control = make(0, L"STATIC", L"", SS_OWNERDRAW, x, y, px(48), px(24));
                row.extra = make(0, L"BUTTON", L"Change…", BS_PUSHBUTTON, x + px(56), y, px(90), px(24));
                break;
            case Field::Type::Hotkey:  // the Windows hotkey control: click it and press the keys; Backspace clears
                row.control = make(WS_EX_CLIENTEDGE, HOTKEY_CLASSW, widen(f.label).c_str(), 0, x, y, px(180), px(24));
                // A bare key or Shift+key becomes Ctrl+Alt+key, as parse() wants a modifier.
                SendMessageW(row.control, HKM_SETRULES, HKCOMB_NONE | HKCOMB_S,
                             MAKELPARAM(HOTKEYF_CONTROL | HOTKEYF_ALT, 0));
                break;
            }
        if (!f.description.empty()) {
            std::wstring tip = widen(f.description);
            for (HWND h : {row.label, row.control}) {
                TTTOOLINFOW ti{sizeof ti, TTF_IDISHWND | TTF_SUBCLASS, wnd_, (UINT_PTR)h};
                ti.lpszText = tip.data();  // copied by the tooltip
                SendMessageW(tooltip_, TTM_ADDTOOLW, 0, (LPARAM)&ti);
            }
        }
        rows_.push_back(row);
    }
    if (std::any_of(page_.fields.begin(), page_.fields.end(), [](const Field& f) { return f.advanced; })) {
        // Its text names it for screen readers, cut off by its width: themed checkboxes ignore the dark text color,
        // so the label beside it shows the name.
        advanced_box_ = make(0, L"BUTTON", L"Show advanced settings", BS_AUTOCHECKBOX, x0, y0, check_width(), px(24));
        advanced_label_ =
            make(0, L"STATIC", L"Show advanced settings", SS_CENTERIMAGE, x0 + px(28), y0, px(300), px(24));
    }
    arrange();
    // Starts from the fields' defaults: the app replaces them with saved values first (plugins::persisted).
    for (auto& row : rows_) {
        row.value = row.field->default_value;
        std::string why;
        check_value(*row.field, row.value, row.value, why);  // normal form; check_page already passed it
        show(row);
        page_.on_change(row.field->key, row.value);
    }
}

PluginPage::~PluginPage() {
    DestroyWindow(tooltip_);  // a popup: not destroyed with the page
    DestroyWindow(wnd_);
}

/// A window's text.
/// @param h The window.
/// @return Its text.
static std::wstring text_of(HWND h) {
    std::wstring s(GetWindowTextLengthW(h), L'\0');
    GetWindowTextW(h, s.data(), (int)s.size() + 1);
    return s;
}

/// Sizes a drop-down to its longest item: at least 260 px, at most max_w; its open list shows whole items.
/// @param combo The drop-down.
/// @param max_w The widest it may be (0 or less: no limit).
static void fit_combo(HWND combo, int max_w) {
    int widest = 0, n = (int)SendMessageW(combo, CB_GETCOUNT, 0, 0);
    for (int i = 0; i < n; ++i) {
        std::wstring item(SendMessageW(combo, CB_GETLBTEXTLEN, i, 0), L'\0');
        SendMessageW(combo, CB_GETLBTEXT, i, (LPARAM)item.data());
        widest = std::max(widest, text_width(combo, item));
    }
    widest += px(40);  // the padding and the arrow
    int w = std::max(px(260), max_w > 0 ? std::min(widest, max_w) : widest);
    SetWindowPos(combo, nullptr, 0, 0, w, px(300), SWP_NOMOVE | SWP_NOZORDER);
    SendMessageW(combo, CB_SETDROPPEDWIDTH, widest + GetSystemMetrics(SM_CXVSCROLL), 0);
}

void PluginPage::arrange() {
    const int row_h = px(36), x0 = px(16), y0 = px(16), gap = px(16);
    RECT client;
    GetClientRect(wnd_, &client);
    // The label column fits the widest label (label_w_), up to 45 % of the page; longer labels wrap to a second line.
    int label_w = label_w_;
    if (client.right > 0) label_w = std::min(label_w, std::max(px(120), (int)client.right * 45 / 100));
    const int control_max = (int)client.right - x0 - label_w - gap;  // what's left right of the labels
    int y = advanced_box_ ? y0 + row_h : y0;
    for (auto& row : rows_)
        if (!row.field->advanced || advanced_) y += row_h;
    int height = client.bottom, total = y + y0 - px(12);
    scroll_ = std::clamp(scroll_, 0, std::max(0, total - height));
    SCROLLINFO si{sizeof si, SIF_RANGE | SIF_PAGE | SIF_POS, 0, total - 1, (UINT)height, scroll_};
    SetScrollInfo(wnd_, SB_VERT, &si, TRUE);  // hides itself when everything fits

    auto place = [](HWND h, int x, int y) { SetWindowPos(h, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER); };
    y = y0 - scroll_;
    if (advanced_box_) {
        place(advanced_box_, x0, y);
        place(advanced_label_, x0 + px(28), y);
        y += row_h;
    }
    for (auto& row : rows_) {
        bool shown = !row.field->advanced || advanced_;
        for (HWND h : {row.label, row.control, row.extra, row.unit})
            if (h) ShowWindow(h, shown ? SW_SHOW : SW_HIDE);
        if (!shown) continue;
        bool wraps = text_width(row.label, text_of(row.label)) + gap > label_w;
        LONG_PTR style = GetWindowLongPtrW(row.label, GWL_STYLE);  // centered vertically only on one line
        SetWindowLongPtrW(row.label, GWL_STYLE, wraps ? style & ~SS_CENTERIMAGE : style | SS_CENTERIMAGE);
        SetWindowPos(row.label, nullptr, x0, wraps ? y - px(5) : y, label_w - gap / 2, wraps ? px(34) : px(24),
                     SWP_NOZORDER);
        place(row.control, x0 + label_w, y);
        if (is_combo(*row.field)) fit_combo(row.control, control_max);
        if (row.field->type == Field::Type::Int &&
            row.extra) {  // the arrows sit right of the box (attached once: it shrank it then)
            RECT r;
            GetWindowRect(row.control, &r);
            place(row.extra, x0 + label_w + (r.right - r.left), y);
            RECT a;
            GetWindowRect(row.extra, &a);
            if (row.unit) place(row.unit, x0 + label_w + (r.right - r.left) + (a.right - a.left) + px(6), y);
        }
        if (row.field->type == Field::Type::Color) place(row.extra, x0 + label_w + px(56), y);
        y += row_h;
    }
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void PluginPage::on_scroll(UINT msg, WPARAM wp) {
    SCROLLINFO si{sizeof si, SIF_ALL};
    GetScrollInfo(wnd_, SB_VERT, &si);
    int pos = scroll_, row_h = px(36);
    if (msg == WM_MOUSEWHEEL)
        pos -= GET_WHEEL_DELTA_WPARAM(wp) * row_h / WHEEL_DELTA;
    else
        switch (LOWORD(wp)) {
        case SB_LINEUP:
            pos -= row_h;
            break;
        case SB_LINEDOWN:
            pos += row_h;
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
    if (pos == scroll_) return;
    scroll_ = pos;
    arrange();  // clamps it
}

void PluginPage::set_advanced(bool on) {
    if (!advanced_box_) return;
    advanced_ = on;
    SendMessageW(advanced_box_, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
    arrange();
}

void PluginPage::show(Row& row) {
    syncing_ = true;
    if (is_combo(*row.field)) {
        auto& c = row.field->choices;
        auto at = std::find(c.begin(), c.end(), row.value);
        SendMessageW(row.control, CB_SETCURSEL, at == c.end() ? (WPARAM)-1 : (WPARAM)(at - c.begin()), 0);
        syncing_ = false;
        return;
    }
    switch (row.field->type) {
    case Field::Type::Text:
    case Field::Type::Folder:
    case Field::Type::File:
    case Field::Type::Int:
        SetWindowTextW(row.control, widen(row.value).c_str());
        break;
    case Field::Type::Bool:
        SendMessageW(row.control, BM_SETCHECK, row.value == "true" ? BST_CHECKED : BST_UNCHECKED, 0);
        break;
    case Field::Type::Choice:  // shown above
        break;
    case Field::Type::Color:
        InvalidateRect(row.control, nullptr, TRUE);
        break;
    case Field::Type::Hotkey: {
        hotkey::Combo c;
        std::string why;
        hotkey::parse(row.value, c, why);  // already checked
        UINT ext = c.vk == VK_INSERT || c.vk == VK_DELETE || c.vk == VK_HOME || c.vk == VK_END || c.vk == VK_PRIOR ||
                           c.vk == VK_NEXT || (c.vk >= VK_LEFT && c.vk <= VK_DOWN)
                       ? HOTKEYF_EXT
                       : 0;
        UINT f = ext | (c.mods & MOD_CONTROL ? HOTKEYF_CONTROL : 0) | (c.mods & MOD_ALT ? HOTKEYF_ALT : 0) |
                 (c.mods & MOD_SHIFT ? HOTKEYF_SHIFT : 0);  // the control has no Win key
        SendMessageW(row.control, HKM_SETHOTKEY, MAKEWORD(c.vk, f), 0);
        break;
    }
    }
    syncing_ = false;
}

std::string PluginPage::read(const Row& row) const {
    if (is_combo(*row.field)) {
        int sel = (int)SendMessageW(row.control, CB_GETCURSEL, 0, 0);
        return sel < 0 || sel >= (int)row.field->choices.size() ? row.value : row.field->choices[sel];
    }
    switch (row.field->type) {
    case Field::Type::Hotkey: {
        WORD k = (WORD)SendMessageW(row.control, HKM_GETHOTKEY, 0, 0);
        BYTE f = HIBYTE(k);
        hotkey::Combo c{(f & HOTKEYF_CONTROL ? (UINT)MOD_CONTROL : 0) | (f & HOTKEYF_ALT ? (UINT)MOD_ALT : 0) |
                            (f & HOTKEYF_SHIFT ? (UINT)MOD_SHIFT : 0),
                        LOBYTE(k)};
        // shortcut: a key without a name in hotkey.h (e.g. ';') reads as "unnamed" and is refused, keeping the old
        // value.
        return c.vk && hotkey::format(c).empty() ? "unnamed" : hotkey::format(c);
    }
    case Field::Type::Bool:
        return SendMessageW(row.control, BM_GETCHECK, 0, 0) == BST_CHECKED ? "true" : "false";
    default: {
        std::wstring text(GetWindowTextLengthW(row.control), L'\0');
        GetWindowTextW(row.control, text.data(), (int)text.size() + 1);
        return narrow(text);
    }
    }
}

void PluginPage::apply(Row& row, const std::string& value, bool announce) {
    if (value == row.value) return;
    row.value = value;
    if (row.field->type == Field::Type::Color) InvalidateRect(row.control, nullptr, TRUE);
    if (announce) LOG_INFO(log_, "setting %s = %s", row.field->key.c_str(), value.c_str());
    page_.on_change(row.field->key, value);
}

bool PluginPage::on_command(WORD code, HWND control) {
    if (control && control == advanced_box_) {
        if (code == BN_CLICKED) set_advanced(SendMessageW(advanced_box_, BM_GETCHECK, 0, 0) == BST_CHECKED);
        return true;
    }
    for (auto& row : rows_) {
        if (row.field->type == Field::Type::Color && control == row.extra) {
            if (code != BN_CLICKED) return true;
            color::Rgba initial;
            color::parse(row.value, initial);
            Row* r = &row;  // rows_ doesn't reallocate after the constructor
            pick_color_(
                widen(row.field->label), initial, [this, r](color::Rgba c) { apply(*r, color::format(c), false); },
                [this, r](bool ok) {
                    if (ok) LOG_INFO(log_, "setting %s = %s", r->field->key.c_str(), r->value.c_str());
                    return r->field->key + "=" + r->value;
                });
            return true;
        }
        if (control != row.control) continue;
        if (syncing_) return true;
        bool changed =
            (row.field->type == Field::Type::Bool && code == BN_CLICKED) ||
            (is_combo(*row.field) && code == CBN_SELCHANGE) ||
            ((is_text(*row.field) || row.field->type == Field::Type::Int || row.field->type == Field::Type::Hotkey) &&
             code == EN_CHANGE);
        std::string value, why;
        // Half-typed or out of range: keep the last valid value until the text is valid again.
        if (changed && check_value(*row.field, read(row), value, why)) apply(row, value, true);
        return true;
    }
    return false;
}

bool PluginPage::draw_item(const DRAWITEMSTRUCT& d, const Theme& theme) {
    for (auto& row : rows_) {
        if (row.field->type != Field::Type::Color || d.hwndItem != row.control) continue;
        color::Rgba c;
        color::parse(row.value, c);
        paint_swatch(d.hDC, d.rcItem, c, theme);
        return true;
    }
    return false;
}

void PluginPage::apply_theme(const wchar_t* explorer, const wchar_t* cfd) {
    for (auto& row : rows_) {
        bool field_style =
            is_text(*row.field) || row.field->type == Field::Type::Int || row.field->type == Field::Type::Choice;
        SetWindowTheme(row.control, field_style ? cfd : explorer, nullptr);
        if (row.extra) SetWindowTheme(row.extra, explorer, nullptr);
    }
    if (advanced_box_) SetWindowTheme(advanced_box_, explorer, nullptr);
    SetWindowTheme(wnd_, explorer, nullptr);  // the scrollbar
}

bool PluginPage::set_choices(const std::string& key, std::vector<std::string> choices) {
    for (size_t i = 0; i < rows_.size(); ++i) {
        Row& row = rows_[i];
        if (row.field->key != key || row.field->type != Field::Type::Choice) continue;
        if (std::find(choices.begin(), choices.end(), row.value) == choices.end()) choices.push_back(row.value);
        page_.fields[i].choices = choices;      // row.field points here
        page_.fields[i].choice_labels.clear();  // they named the old choices
        syncing_ = true;
        SendMessageW(row.control, CB_RESETCONTENT, 0, 0);
        for (size_t c = 0; c < choices.size(); ++c)
            SendMessageW(row.control, CB_ADDSTRING, 0, (LPARAM)choice_text(*row.field, c).c_str());
        syncing_ = false;
        show(row);
        arrange();  // the drop-down fits its new items
        return true;
    }
    return false;
}

bool PluginPage::get(const std::string& key, std::string& out) const {
    for (auto& row : rows_) {
        if (row.field->key != key) continue;
        out = row.value;
        return true;
    }
    return false;
}

const Field* PluginPage::field(const std::string& key) const {
    for (auto& row : rows_)
        if (row.field->key == key) return row.field;
    return nullptr;
}

bool PluginPage::set(const std::string& key, const std::string& value, std::string& why) {
    for (auto& row : rows_) {
        if (row.field->key != key) continue;
        std::string normal;
        if (!check_value(*row.field, value, normal, why)) return false;
        apply(row, normal, true);
        show(row);
        return true;
    }
    why = "no field " + key;
    return false;
}

}  // namespace rty::app
