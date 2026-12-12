/// @file
/// Implementation of rty/app/plugin_page.h.
/// @ingroup app
#include "rty/app/plugin_page.h"
#include <algorithm>
#include <commctrl.h>
#include <uxtheme.h>
#include "rty/core/hotkey.h"
#include "rty/core/utf8.h"
#include "rty/plugins/fields.h"

namespace rty::app {

using plugins::Field;

PluginPage::PluginPage(HINSTANCE inst, HWND parent, HFONT font, const std::string& plugin,
                       const plugins::SettingsPage& page, PickColor pick_color, const logging::Logger& parent_log)
    : log_(plugin, parent_log), plugin_(plugin), page_(page), pick_color_(std::move(pick_color)) {
    const int label_w = 170, row_h = 36, x0 = 16, y0 = 16;
    wnd_ =
        CreateWindowExW(0, L"rty-debug-page", L"", WS_CHILD | WS_VSCROLL, 0, 0, 0, 0, parent, nullptr, inst, nullptr);
    SetWindowLongPtrW(wnd_, GWLP_USERDATA, (LONG_PTR)this);  // the page proc passes scrolling here
    auto make = [&](DWORD ex, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h) {
        HWND hw =
            CreateWindowExW(ex, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, wnd_, nullptr, inst, nullptr);
        SendMessageW(hw, WM_SETFONT, (WPARAM)font, FALSE);
        return hw;
    };

    rows_.reserve(page_.fields.size());
    for (size_t i = 0; i < page_.fields.size(); ++i) {
        const Field& f = page_.fields[i];
        int x = x0 + label_w, y = y0 + (int)i * row_h;
        Row row{&f};
        row.label = make(0, L"STATIC", widen(f.label).c_str(), SS_CENTERIMAGE, x0, y, label_w, 24);
        switch (f.type) {
        case Field::Type::Text:
            row.control = make(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, x, y, 260, 24);
            break;
        case Field::Type::Int:
            row.control = make(WS_EX_CLIENTEDGE, L"EDIT", L"", f.min >= 0 ? ES_NUMBER : 0, x, y, 90, 24);
            row.extra = make(0, UPDOWN_CLASSW, nullptr,
                             UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS, 0, 0, 0, 0);
            SendMessageW(row.extra, UDM_SETBUDDY, (WPARAM)row.control, 0);
            SendMessageW(row.extra, UDM_SETRANGE32, f.min, f.max);
            break;
        case Field::Type::Bool:  // no text on the box itself: themed checkboxes ignore the dark text color
            row.control = make(0, L"BUTTON", L"", BS_AUTOCHECKBOX, x, y, 24, 24);
            break;
        case Field::Type::Choice:
            row.control = make(0, WC_COMBOBOXW, L"", WS_VSCROLL | CBS_DROPDOWNLIST, x, y, 260, 300);
            for (auto& c : f.choices) SendMessageW(row.control, CB_ADDSTRING, 0, (LPARAM)widen(c).c_str());
            break;
        case Field::Type::Color:
            row.control = make(0, L"STATIC", L"", SS_OWNERDRAW, x, y, 48, 24);
            row.extra = make(0, L"BUTTON", L"Change…", BS_PUSHBUTTON, x + 56, y, 90, 24);
            break;
        case Field::Type::Hotkey:  // the Windows hotkey control: click it and press the keys; Backspace clears
            row.control = make(WS_EX_CLIENTEDGE, HOTKEY_CLASSW, L"", 0, x, y, 180, 24);
            // A bare key or Shift+key becomes Ctrl+Alt+key, as parse() wants a modifier.
            SendMessageW(row.control, HKM_SETRULES, HKCOMB_NONE | HKCOMB_S,
                         MAKELPARAM(HOTKEYF_CONTROL | HOTKEYF_ALT, 0));
            break;
        }
        rows_.push_back(row);
    }
    if (std::any_of(page_.fields.begin(), page_.fields.end(), [](const Field& f) { return f.advanced; })) {
        // No text on the box itself: themed checkboxes ignore the dark text color.
        advanced_box_ = make(0, L"BUTTON", L"", BS_AUTOCHECKBOX, x0, y0, 24, 24);
        advanced_label_ = make(0, L"STATIC", L"Show advanced settings", SS_CENTERIMAGE, x0 + 28, y0, 300, 24);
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

PluginPage::~PluginPage() { DestroyWindow(wnd_); }

void PluginPage::arrange() {
    const int label_w = 170, row_h = 36, x0 = 16, y0 = 16;
    int y = advanced_box_ ? y0 + row_h : y0;
    for (auto& row : rows_)
        if (!row.field->advanced || advanced_) y += row_h;
    RECT client;
    GetClientRect(wnd_, &client);
    int height = client.bottom, total = y + y0 - 12;
    scroll_ = std::clamp(scroll_, 0, std::max(0, total - height));
    SCROLLINFO si{sizeof si, SIF_RANGE | SIF_PAGE | SIF_POS, 0, total - 1, (UINT)height, scroll_};
    SetScrollInfo(wnd_, SB_VERT, &si, TRUE);  // hides itself when everything fits

    auto place = [](HWND h, int x, int y) { SetWindowPos(h, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER); };
    y = y0 - scroll_;
    if (advanced_box_) {
        place(advanced_box_, x0, y);
        place(advanced_label_, x0 + 28, y);
        y += row_h;
    }
    for (auto& row : rows_) {
        bool shown = !row.field->advanced || advanced_;
        for (HWND h : {row.label, row.control, row.extra})
            if (h) ShowWindow(h, shown ? SW_SHOW : SW_HIDE);
        if (!shown) continue;
        place(row.label, x0, y);
        place(row.control, x0 + label_w, y);
        if (row.field->type ==
            Field::Type::Int) {  // the arrows sit right of the box (attached once: it shrank it then)
            RECT r;
            GetWindowRect(row.control, &r);
            place(row.extra, x0 + label_w + (r.right - r.left), y);
        }
        if (row.field->type == Field::Type::Color) place(row.extra, x0 + label_w + 56, y);
        y += row_h;
    }
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

void PluginPage::on_scroll(UINT msg, WPARAM wp) {
    SCROLLINFO si{sizeof si, SIF_ALL};
    GetScrollInfo(wnd_, SB_VERT, &si);
    int pos = scroll_, row_h = 36;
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
    switch (row.field->type) {
    case Field::Type::Text:
    case Field::Type::Int:
        SetWindowTextW(row.control, widen(row.value).c_str());
        break;
    case Field::Type::Bool:
        SendMessageW(row.control, BM_SETCHECK, row.value == "true" ? BST_CHECKED : BST_UNCHECKED, 0);
        break;
    case Field::Type::Choice:
        SendMessageW(row.control, CB_SETCURSEL,
                     SendMessageW(row.control, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)widen(row.value).c_str()), 0);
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
    case Field::Type::Choice: {
        int sel = (int)SendMessageW(row.control, CB_GETCURSEL, 0, 0);
        if (sel < 0) return row.value;
        std::wstring text(SendMessageW(row.control, CB_GETLBTEXTLEN, sel, 0), L'\0');
        SendMessageW(row.control, CB_GETLBTEXT, sel, (LPARAM)text.data());
        return narrow(text);
    }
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
        bool changed = (row.field->type == Field::Type::Bool && code == BN_CLICKED) ||
                       (row.field->type == Field::Type::Choice && code == CBN_SELCHANGE) ||
                       ((row.field->type == Field::Type::Text || row.field->type == Field::Type::Int ||
                         row.field->type == Field::Type::Hotkey) &&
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
        bool field_style = row.field->type == Field::Type::Text || row.field->type == Field::Type::Int ||
                           row.field->type == Field::Type::Choice;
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
        page_.fields[i].choices = choices;  // row.field points here
        syncing_ = true;
        SendMessageW(row.control, CB_RESETCONTENT, 0, 0);
        for (auto& c : choices) SendMessageW(row.control, CB_ADDSTRING, 0, (LPARAM)widen(c).c_str());
        syncing_ = false;
        show(row);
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
