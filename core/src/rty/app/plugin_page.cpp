/// @file
/// Implementation of rty/app/plugin_page.h.
/// @ingroup app
#include "rty/app/plugin_page.h"
#include <algorithm>
#include <map>
#include <thread>
#include <commctrl.h>
#include <shellapi.h>
#include <shobjidl.h>
#include "rty/app/shell.h"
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

/// Whether an Int field is a slider: its style says so, and it isn't advanced (advanced ones are number boxes).
/// @param f The field.
/// @return True for a slider.
static bool is_slider(const Field& f) {
    return f.type == Field::Type::Int && f.choices.empty() && f.style == Field::Style::Slider && !f.advanced;
}

PluginPage::PluginPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette,
                       const std::string& plugin, const plugins::SettingsPage& page, PickColor pick_color,
                       const logging::Logger& parent_log, const std::function<void(Page&, bool advanced)>& extra,
                       bool extra_advanced, bool primary_on_home,
                       const std::function<void(Page&, const std::string& key, Page::RowId row)>& after_field)
    : log_(plugin, parent_log),
      plugin_(plugin),
      page_(page),
      pick_color_(std::move(pick_color)),
      view_(inst, parent, fonts, palette),
      on_home_(primary_on_home) {
    rows_.reserve(page_.fields.size());  // the controls' callbacks keep pointers to rows
    for (auto& f : page_.fields) rows_.push_back({&f});

    // The normal fields by group (in the order the groups first come), then the advanced ones the same way.
    std::map<std::string, Page::RowId> ids;  // a field's key -> its row, for depends_on
    auto pass = [&](bool advanced) {
        std::vector<std::string> groups;
        for (auto& f : page_.fields)
            if (!on_home(f) && f.advanced == advanced &&
                std::find(groups.begin(), groups.end(), f.group) == groups.end())
                groups.push_back(f.group);
        for (auto& g : groups) {
            // An advanced group needs a heading: without one its card would read as part of the toggle's.
            view_.group(widen(g.empty() && advanced ? "Advanced" : g), advanced);
            for (auto& row : rows_) {
                const Field& f = *row.field;
                if (on_home(f) || f.advanced != advanced || f.group != g) continue;
                auto parent = ids.find(f.depends_on);
                row.id = ids[f.key] = build(row, f.depends_on.empty() || parent == ids.end() ? -1 : parent->second);
                if (after_field && !advanced) after_field(view_, f.key, row.id);
            }
        }
    };
    if (!page_.description.empty()) view_.intro(widen(page_.description));
    if (extra) extra(view_, false);
    pass(false);
    if (extra_advanced ||
        std::any_of(page_.fields.begin(), page_.fields.end(), [](const Field& f) { return f.advanced; })) {
        std::vector<std::wstring> names;
        if (extra_advanced) names.push_back(L"More models");  // shortcut: Speech model's is the only extra so far
        for (auto& f : page_.fields)
            if (f.advanced && !on_home(f)) names.push_back(widen(f.label));
        view_.advanced_row(advanced_text(names));
        if (extra) extra(view_, true);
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
    view_.set_id(id, plugin_ + "." + f.key);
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
            // A number is taken when the box is left, not at every digit (typing 2000 isn't 2, 20 and 200 first), and
            // text that isn't a valid number gives way to the value in use (#205).
            row.control = view_.add_edit(id, 90, f.min >= 0, L"", nullptr);
            view_.on_leave(row.control, [this, r] {
                entered(*r, narrow(Page::text_of(r->control)));
                show(*r);
            });
            // A unit column of one width, empty or not, so all number boxes end at one edge ("dBFS" fits).
            view_.add_text(id, widen(f.unit), 40);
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
    case Field::Type::Hotkey:
        row.control = view_.add_keys(id, "", [this, r](const std::string& keys) {
            entered(*r, keys);
            view_.set_keys(r->control, r->value);  // what was kept: an invalid shortcut keeps the old one
        });
        break;
    case Field::Type::Folder:  // the path, shortened in the middle when long; Open shows it in Explorer
        row.control = view_.add_text(id, L"", 420, true);
        view_.add_button(id, L"Open", [r] {
            ShellExecuteW(nullptr, L"open", widen(r->value).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        });
        view_.add_button(id, L"Change…", [this, r] { browse(*r); });
        break;
    case Field::Type::File:
        row.control = view_.add_text(id, L"", 420, true);
        view_.add_button(id, L"Choose file…", [this, r] { browse(*r); });
        break;
    }
    return id;
}

bool on_dialog_thread(const std::function<void()>& work) {
    DWORD thread_id = 0;
    HANDLE started = CreateEventW(nullptr, TRUE, FALSE, nullptr), done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    std::thread thread([&] {
        thread_id = GetCurrentThreadId();
        SetEvent(started);
        HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        work();
        if (SUCCEEDED(com)) CoUninitialize();
        SetEvent(done);
    });
    WaitForSingleObject(started, INFINITE);  // its id is known before a quit can need it
    CloseHandle(started);
    bool quit = false;
    int code = 0;
    while (MsgWaitForMultipleObjects(1, &done, FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {  // the work's thread doesn't see it: close its windows
                quit = true, code = (int)msg.wParam;
                EnumThreadWindows(thread_id, [](HWND w, LPARAM) { return PostMessageW(w, WM_CLOSE, 0, 0), TRUE; }, 0);
                continue;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    thread.join();
    CloseHandle(done);
    if (quit) PostQuitMessage(code);  // for the app's own message loop
    return !quit;
}

/// A thread's COM mode, for dialog_check().
/// @return "sta", "mta", "none" (COM not initialised) or "other".
static std::string apartment() {
    APTTYPE type;
    APTTYPEQUALIFIER qualifier;
    HRESULT r = CoGetApartmentType(&type, &qualifier);
    if (r == CO_E_NOTINITIALIZED) return "none";
    if (FAILED(r)) return "other";
    return type == APTTYPE_STA || type == APTTYPE_MAINSTA ? "sta" : type == APTTYPE_MTA ? "mta" : "other";
}

std::string dialog_check() {
    std::string made, thread;
    on_dialog_thread([&] {
        IFileOpenDialog* dlg = nullptr;
        made = SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))
                   ? "made"
                   : "failed";
        if (dlg) dlg->Release();
        thread = apartment();
    });
    return "ok dialog=" + made + " thread=" + thread + " main=" + apartment();
}

void PluginPage::browse(Row& row) {
    const Field& f = *row.field;
    bool folder = f.type == Field::Type::Folder;
    std::wstring value = widen(row.value), title = widen(f.label), filter = widen(f.filter), picked;
    bool failed = false;
    HWND owner = GetAncestor(view_.hwnd(), GA_ROOT);
    // Modal for the user (the dialog disables its owner), but the app's windows keep answering meanwhile.
    bool quit = !on_dialog_thread([&] {
        IFileOpenDialog* dlg = nullptr;
        if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) {
            failed = true;
            return;
        }
        DWORD options = 0;
        dlg->GetOptions(&options);
        dlg->SetOptions(options | FOS_FORCEFILESYSTEM | (folder ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST));
        dlg->SetTitle(title.c_str());
        // "Name|*.a;*.b" from the field, then every file.
        std::wstring name = filter.substr(0, filter.find(L'|'));
        std::wstring spec = filter.find(L'|') == std::wstring::npos ? L"" : filter.substr(filter.find(L'|') + 1);
        std::vector<COMDLG_FILTERSPEC> specs;
        if (!folder && !spec.empty()) specs.push_back({name.c_str(), spec.c_str()});
        if (!folder) specs.push_back({L"All files", L"*.*"});
        if (!specs.empty()) dlg->SetFileTypes((UINT)specs.size(), specs.data());
        if (!value.empty()) {  // starts where the value is
            std::wstring at = folder ? value : value.substr(0, value.find_last_of(L"\\/"));
            IShellItem* item = nullptr;
            if (SUCCEEDED(SHCreateItemFromParsingName(at.c_str(), nullptr, IID_PPV_ARGS(&item)))) {
                dlg->SetFolder(item);
                item->Release();
            }
        }
        IShellItem* result = nullptr;
        if (SUCCEEDED(dlg->Show(owner)) && SUCCEEDED(dlg->GetResult(&result))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(result->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                picked = path;
                CoTaskMemFree(path);
            }
            result->Release();
        }
        dlg->Release();
    });
    // Pages are destroyed only after the app's message loop ends, which a quit reaches only once this returned.
    if (quit) return;
    if (failed) {
        LOG_ERROR(log_, "can't open the %s dialog", folder ? "folder" : "file");
        return;
    }
    if (picked.empty()) return;
    entered(row, narrow(picked));
    show(row);
    view_.arrange();
}

bool PluginPage::type(const std::string& key, const std::string& text, std::string& box) {
    for (auto& row : rows_) {
        if (row.field->key != key || !row.control) continue;
        wchar_t cls[16] = L"";
        GetClassNameW(row.control, cls, 16);
        if (lstrcmpiW(cls, L"EDIT") != 0) return false;
        SetFocus(row.control);
        SetWindowTextW(row.control, widen(text).c_str());  // EN_CHANGE, as keys typed would
        SetFocus(GetParent(row.control));                  // and the box is left
        box = narrow(Page::text_of(row.control));
        return true;
    }
    return false;
}

void PluginPage::show(Row& row) {
    if (!row.control) return;  // shown on Home, not here
    syncing_ = true;
    const Field& f = *row.field;
    if (!f.choices.empty() && (f.type == Field::Type::Choice || f.type == Field::Type::Int)) {
        auto at = std::find(f.choices.begin(), f.choices.end(), row.value);
        view_.select(row.control, at == f.choices.end() ? -1 : (int)(at - f.choices.begin()));
        syncing_ = false;
        return;
    }
    switch (f.type) {
    case Field::Type::Int:
        if (is_slider(f)) {
            view_.set_value(row.control, std::atoi(row.value.c_str()));
            break;
        }
        [[fallthrough]];
    case Field::Type::Text:
    case Field::Type::Choice:
        view_.set_text(row.control, widen(row.value));
        break;
    case Field::Type::Folder:
        view_.set_text(row.control, row.value.empty() ? L"No folder chosen" : widen(row.value));
        break;
    case Field::Type::File:
        view_.set_text(row.control, row.value.empty() ? L"No file chosen" : widen(row.value));
        break;
    case Field::Type::Bool:
        view_.set_on(row.control, row.value == "true");
        break;
    case Field::Type::Color:
        view_.redraw(row.control);
        break;
    case Field::Type::Hotkey:
        view_.set_keys(row.control, row.value);
        break;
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
    if (row.field->type == Field::Type::Color) view_.redraw(row.control);
    if (announce) LOG_INFO(log_, "setting %s = %s", row.field->key.c_str(), value.c_str());
    page_.on_change(row.field->key, value);
    if (on_update) on_update(row.field->key);
}

bool PluginPage::set_active(const std::string& key, bool on, const std::string& why) {
    for (auto& r : rows_) {
        if (r.field->key != key || r.id < 0) continue;
        view_.set_greyed(r.control, !on);
        const std::string& base = r.field->description;
        view_.set_description(r.id, widen(on || why.empty() ? base : base.empty() ? why : base + ". " + why));
        return true;
    }
    return false;
}

bool PluginPage::show_field(const std::string& key, bool shown) {
    for (auto& r : rows_)
        if (r.field->key == key && r.id >= 0) return view_.show_row(r.id, shown), true;
    return false;
}

bool PluginPage::set_choices(const std::string& key, std::vector<std::string> choices,
                             std::vector<std::string> labels) {
    for (size_t i = 0; i < rows_.size(); ++i) {
        Row& row = rows_[i];
        if (row.field->key != key || row.field->type != Field::Type::Choice) continue;
        if (std::find(choices.begin(), choices.end(), row.value) == choices.end()) choices.push_back(row.value);
        page_.fields[i].choices = choices;  // row.field points here
        page_.fields[i].choice_labels = std::move(labels);
        if (row.control) {
            syncing_ = true;
            std::vector<std::wstring> texts;
            for (size_t c = 0; c < choices.size(); ++c) texts.push_back(choice_text(*row.field, c));
            view_.set_items(row.control, texts);
            syncing_ = false;
            show(row);
            view_.arrange();  // the drop-down fits its new items
        }
        if (on_update) on_update(key);
        return true;
    }
    return false;
}

void PluginPage::link_hotkeys(PluginPage& other) {
    std::vector<std::pair<std::string, HWND>> chips;  // field key, chips here
    for (auto& f : other.page_.fields) {
        if (f.type != Field::Type::Hotkey) continue;
        if (chips.empty()) view_.group(widen(other.title()));
        std::string value;
        other.get(f.key, value);
        std::string key = f.key;
        chips.push_back(
            {key, view_.add_keys(view_.row(widen(f.label), L""), value, [this, &other, key](const std::string& keys) {
                 std::string why, kept;
                 other.set(key, keys, why);  // invalid: keeps the old one
                 other.get(key, kept);
                 for (auto& [k, c] : link_chips_)
                     if (k == other.plugin() + "/" + key) view_.set_keys(c, kept);
             })});
    }
    if (chips.empty()) return;
    for (auto& [k, c] : chips) link_chips_.push_back({other.plugin() + "/" + k, c});
    auto before = other.on_update;  // a change on its own page shows here
    other.on_update = [this, &other, before](const std::string& key) {
        if (before) before(key);
        std::string value;
        if (!other.get(key, value)) return;
        for (auto& [k, c] : link_chips_)
            if (k == other.plugin() + "/" + key) view_.set_keys(c, value);
    };
    view_.arrange();
}

bool PluginPage::capture_keys(const std::string& key, std::string& button) {
    for (auto& row : rows_) {
        if (row.field->key != key || row.field->type != Field::Type::Hotkey) continue;
        button = narrow(view_.capture_keys(row.control));
        return true;
    }
    return false;
}

std::vector<const Field*> PluginPage::primary_fields() const {
    std::vector<const Field*> out;
    for (auto& f : page_.fields)
        if (on_home(f)) out.push_back(&f);
    return out;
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
