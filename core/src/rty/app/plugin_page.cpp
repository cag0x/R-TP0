/// @file
/// Implementation of rty/app/plugin_page.h.
/// @ingroup app
#include "rty/app/plugin_page.h"
#include <algorithm>
#include <map>
#include <commctrl.h>
#include <shellapi.h>
#include <shobjidl.h>
#include "rty/app/shell.h"
#include "rty/core/hotkey.h"
#include "rty/core/utf8.h"
#include "rty/plugins/fields.h"

namespace rty::app {

using plugins::Field;

/// What a drop-down or a slider shows for a field's choice.
/// @param f The field.
/// @param i The choice's place.
/// @return Its label, or the value itself.
static std::wstring choice_text(const Field& f, size_t i) {
    return widen(i < f.choice_labels.size() ? f.choice_labels[i] : f.choices[i]);
}

/// A number with its unit: "28 px", "15%".
/// @param f The field.
/// @param v The number.
/// @return The text.
static std::wstring with_unit(const Field& f, int v) {
    std::wstring n = std::to_wstring(v);
    if (f.unit.empty()) return n;
    return n + (f.unit == "%" ? L"" : L" ") + widen(f.unit);
}

/// The hotkey control's flags for a combo.
/// @param c The combo.
/// @return MAKEWORD(vk, HOTKEYF_*).
static WORD hotkey_word(const hotkey::Combo& c) {
    UINT ext = c.vk == VK_INSERT || c.vk == VK_DELETE || c.vk == VK_HOME || c.vk == VK_END || c.vk == VK_PRIOR ||
                       c.vk == VK_NEXT || (c.vk >= VK_LEFT && c.vk <= VK_DOWN)
                   ? HOTKEYF_EXT
                   : 0;
    UINT f = ext | (c.mods & MOD_CONTROL ? HOTKEYF_CONTROL : 0) | (c.mods & MOD_ALT ? HOTKEYF_ALT : 0) |
             (c.mods & MOD_SHIFT ? HOTKEYF_SHIFT : 0);  // the control has no Win key
    return MAKEWORD(c.vk, f);
}

/// What a hotkey control holds.
/// @param control The control.
/// @return The combo as text, "" for none.
static std::string hotkey_text(HWND control) {
    WORD k = (WORD)SendMessageW(control, HKM_GETHOTKEY, 0, 0);
    BYTE f = HIBYTE(k);
    hotkey::Combo c{(f & HOTKEYF_CONTROL ? (UINT)MOD_CONTROL : 0) | (f & HOTKEYF_ALT ? (UINT)MOD_ALT : 0) |
                        (f & HOTKEYF_SHIFT ? (UINT)MOD_SHIFT : 0),
                    LOBYTE(k)};
    // shortcut: a key without a name in hotkey.h (e.g. ';') reads as "unnamed" and is refused, keeping the old value.
    return c.vk && hotkey::format(c).empty() ? "unnamed" : hotkey::format(c);
}

/// Whether an Int field is a slider: its style says so, and it isn't advanced (advanced ones are number boxes).
/// @param f The field.
/// @return True for a slider.
static bool is_slider(const Field& f) {
    return f.type == Field::Type::Int && f.choices.empty() && f.style == Field::Style::Slider && !f.advanced;
}

PluginPage::PluginPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette,
                       const std::string& plugin, const plugins::SettingsPage& page, PickColor pick_color,
                       const logging::Logger& parent_log)
    : log_(plugin, parent_log),
      plugin_(plugin),
      page_(page),
      pick_color_(std::move(pick_color)),
      view_(inst, parent, fonts, palette) {
    rows_.reserve(page_.fields.size());  // the controls' callbacks keep pointers to rows
    for (auto& f : page_.fields) rows_.push_back({&f});

    // The normal fields by group (in the order the groups first come), then the advanced ones the same way.
    std::map<std::string, Page::RowId> ids;  // a field's key -> its row, for depends_on
    auto pass = [&](bool advanced) {
        std::vector<std::string> groups;
        for (auto& f : page_.fields)
            if (f.advanced == advanced && std::find(groups.begin(), groups.end(), f.group) == groups.end())
                groups.push_back(f.group);
        for (auto& g : groups) {
            // An advanced group needs a heading: without one its card would read as part of the toggle's.
            view_.group(widen(g.empty() && advanced ? "Advanced" : g), advanced);
            for (auto& row : rows_) {
                const Field& f = *row.field;
                if (f.advanced != advanced || f.group != g) continue;
                auto parent = ids.find(f.depends_on);
                ids[f.key] = build(row, f.depends_on.empty() || parent == ids.end() ? -1 : parent->second);
            }
        }
    };
    pass(false);
    if (std::any_of(page_.fields.begin(), page_.fields.end(), [](const Field& f) { return f.advanced; })) {
        view_.advanced_row(L"Technical settings most people never need to change.");
        pass(true);
    }
    // Starts from the fields' defaults: the app replaces them with saved values first (plugins::persisted).
    for (auto& row : rows_) {
        row.value = row.field->default_value;
        std::string why;
        check_value(*row.field, row.value, row.value, why);  // normal form; check_page already passed it
        show(row);
        page_.on_change(row.field->key, row.value);
    }
    view_.arrange();
}

Page::RowId PluginPage::build(Row& row, Page::RowId parent) {
    const Field& f = *row.field;
    Row* r = &row;
    Page::RowId id = view_.row(widen(f.label), widen(f.description), parent);
    auto pick = [this, r](int i) {
        if (!syncing_ && i >= 0 && i < (int)r->field->choices.size()) entered(*r, r->field->choices[i]);
    };
    if (!f.choices.empty() && (f.type == Field::Type::Choice || f.type == Field::Type::Int)) {
        std::vector<std::wstring> items;
        for (size_t i = 0; i < f.choices.size(); ++i) items.push_back(choice_text(f, i));
        row.control = view_.add_dropdown(id, items, -1, pick);
        return id;
    }
    switch (f.type) {
    case Field::Type::Bool:
        row.control = view_.add_toggle(id, false, [this, r](bool on) {
            if (!syncing_) entered(*r, on ? "true" : "false");
        });
        break;
    case Field::Type::Int:
        if (is_slider(f)) {
            row.control = view_.add_slider(
                id, f.min, f.max, f.min, [r](int v) { return with_unit(*r->field, v); },
                [this, r](int v) {
                    if (!syncing_) entered(*r, std::to_string(v));
                });
        } else {
            row.control = view_.add_edit(id, 90, f.min >= 0, L"", [this, r](const std::wstring& text) {
                if (!syncing_) entered(*r, narrow(text));
            });
            if (!f.unit.empty()) view_.add_text(id, widen(f.unit));
        }
        break;
    case Field::Type::Text:
    case Field::Type::Choice:  // without choices: nothing to pick, the value as text
        row.control = view_.add_edit(id, 260, false, L"", [this, r](const std::wstring& text) {
            if (!syncing_) entered(*r, narrow(text));
        });
        break;
    case Field::Type::Color:
        row.control = view_.add_drawn(id, 48, widen(f.label), [r](HDC dc, const RECT& rc, const Palette& p) {
            color::Rgba c;
            color::parse(r->value, c);
            paint_swatch(dc, rc, c, Theme{p.dark, p.text, p.bg, p.field});
        });
        view_.add_button(id, L"Change…", [this, r] {
            color::Rgba initial;
            color::parse(r->value, initial);
            pick_color_(
                widen(r->field->label), initial, [this, r](color::Rgba c) { apply(*r, color::format(c), false); },
                [this, r](bool ok) {
                    if (ok) LOG_INFO(log_, "setting %s = %s", r->field->key.c_str(), r->value.c_str());
                    return r->field->key + "=" + r->value;
                });
        });
        break;
    case Field::Type::Hotkey: {  // the Windows hotkey control: click it and press the keys; Backspace clears
        HWND hk = CreateWindowExW(0, HOTKEY_CLASSW, widen(f.label).c_str(), WS_CHILD | WS_TABSTOP, 0, 0, 0, 0,
                                  view_.hwnd(), nullptr, GetModuleHandleW(nullptr), nullptr);
        // A bare key or Shift+key becomes Ctrl+Alt+key, as parse() wants a modifier.
        SendMessageW(hk, HKM_SETRULES, HKCOMB_NONE | HKCOMB_S, MAKELPARAM(HOTKEYF_CONTROL | HOTKEYF_ALT, 0));
        view_.add_control(id, hk, 180, [this, r] {
            if (!syncing_) entered(*r, hotkey_text(r->control));
        });
        row.control = hk;
        break;
    }
    case Field::Type::Folder:  // the path, shortened in the middle when long; Open shows it in Explorer
        row.control = view_.add_text(id, L"", 260, true);
        view_.add_button(id, L"Open", [r] {
            ShellExecuteW(nullptr, L"open", widen(r->value).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        });
        view_.add_button(id, L"Change…", [this, r] { browse(*r); });
        break;
    case Field::Type::File:
        row.control = view_.add_text(id, L"", 260, true);
        view_.add_button(id, L"Choose file…", [this, r] { browse(*r); });
        break;
    }
    return id;
}

void PluginPage::browse(Row& row) {
    const Field& f = *row.field;
    bool folder = f.type == Field::Type::Folder;
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) {
        LOG_ERROR(log_, "can't open the %s dialog", folder ? "folder" : "file");
        return;
    }
    DWORD options = 0;
    dlg->GetOptions(&options);
    dlg->SetOptions(options | FOS_FORCEFILESYSTEM | (folder ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST));
    dlg->SetTitle(widen(f.label).c_str());
    // "Name|*.a;*.b" from the field, then every file.
    std::wstring filter = widen(f.filter), name = filter.substr(0, filter.find(L'|'));
    std::wstring spec = filter.find(L'|') == std::wstring::npos ? L"" : filter.substr(filter.find(L'|') + 1);
    std::vector<COMDLG_FILTERSPEC> specs;
    if (!folder && !spec.empty()) specs.push_back({name.c_str(), spec.c_str()});
    if (!folder) specs.push_back({L"All files", L"*.*"});
    if (!specs.empty()) dlg->SetFileTypes((UINT)specs.size(), specs.data());
    if (!row.value.empty()) {  // starts where the value is
        std::wstring at = widen(row.value);
        if (!folder) at = at.substr(0, at.find_last_of(L"\\/"));
        IShellItem* item = nullptr;
        if (SUCCEEDED(SHCreateItemFromParsingName(at.c_str(), nullptr, IID_PPV_ARGS(&item)))) {
            dlg->SetFolder(item);
            item->Release();
        }
    }
    IShellItem* result = nullptr;
    if (SUCCEEDED(dlg->Show(GetAncestor(view_.hwnd(), GA_ROOT))) && SUCCEEDED(dlg->GetResult(&result))) {
        PWSTR path = nullptr;
        if (SUCCEEDED(result->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
            entered(row, narrow(path));
            show(row);
            view_.arrange();
            CoTaskMemFree(path);
        }
        result->Release();
    }
    dlg->Release();
}

void PluginPage::show(Row& row) {
    syncing_ = true;
    const Field& f = *row.field;
    if (!f.choices.empty() && (f.type == Field::Type::Choice || f.type == Field::Type::Int)) {
        auto at = std::find(f.choices.begin(), f.choices.end(), row.value);
        SendMessageW(row.control, CB_SETCURSEL, at == f.choices.end() ? (WPARAM)-1 : (WPARAM)(at - f.choices.begin()),
                     0);
        syncing_ = false;
        return;
    }
    switch (f.type) {
    case Field::Type::Int:
        if (is_slider(f)) {
            SendMessageW(row.control, TBM_SETPOS, TRUE, std::atoi(row.value.c_str()));
            view_.slider_moved(row.control);
            break;
        }
        [[fallthrough]];
    case Field::Type::Text:
    case Field::Type::Choice:
    case Field::Type::Folder:
        SetWindowTextW(row.control, widen(row.value).c_str());
        break;
    case Field::Type::File:
        SetWindowTextW(row.control, row.value.empty() ? L"No file chosen" : widen(row.value).c_str());
        break;
    case Field::Type::Bool:
        SendMessageW(row.control, BM_SETCHECK, row.value == "true" ? BST_CHECKED : BST_UNCHECKED, 0);
        InvalidateRect(row.control, nullptr, TRUE);
        break;
    case Field::Type::Color:
        InvalidateRect(row.control, nullptr, TRUE);
        break;
    case Field::Type::Hotkey: {
        hotkey::Combo c;
        std::string why;
        hotkey::parse(row.value, c, why);  // already checked
        SendMessageW(row.control, HKM_SETHOTKEY, hotkey_word(c), 0);
        break;
    }
    }
    syncing_ = false;
}

void PluginPage::entered(Row& row, const std::string& value) {
    std::string normal, why;
    // Half-typed or out of range: keep the last valid value until the text is valid again.
    if (check_value(*row.field, value, normal, why)) apply(row, normal, true);
}

void PluginPage::apply(Row& row, const std::string& value, bool announce) {
    if (value == row.value) return;
    row.value = value;
    if (row.field->type == Field::Type::Color) InvalidateRect(row.control, nullptr, TRUE);
    if (announce) LOG_INFO(log_, "setting %s = %s", row.field->key.c_str(), value.c_str());
    page_.on_change(row.field->key, value);
}

bool PluginPage::set_choices(const std::string& key, std::vector<std::string> choices) {
    for (size_t i = 0; i < rows_.size(); ++i) {
        Row& row = rows_[i];
        if (row.field->key != key || row.field->type != Field::Type::Choice || !row.control) continue;
        if (std::find(choices.begin(), choices.end(), row.value) == choices.end()) choices.push_back(row.value);
        page_.fields[i].choices = choices;      // row.field points here
        page_.fields[i].choice_labels.clear();  // they named the old choices
        syncing_ = true;
        SendMessageW(row.control, CB_RESETCONTENT, 0, 0);
        for (size_t c = 0; c < choices.size(); ++c)
            SendMessageW(row.control, CB_ADDSTRING, 0, (LPARAM)choice_text(*row.field, c).c_str());
        syncing_ = false;
        view_.fit_dropdown(row.control);
        show(row);
        view_.arrange();  // the drop-down fits its new items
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
        // A toggle shows or hides the rows nested under it; a path's width follows its text.
        if (row.field->type == Field::Type::Bool || row.field->type == Field::Type::Folder ||
            row.field->type == Field::Type::File)
            view_.arrange();
        return true;
    }
    why = "no field " + key;
    return false;
}

}  // namespace rty::app
