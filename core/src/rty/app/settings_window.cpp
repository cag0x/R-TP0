/// @file
/// Implementation of rty/app/settings_window.h.
/// @ingroup app
#include "rty/app/settings_window.h"
#include "rty/app/app_icon.h"
#include "rty/core/utf8.h"
#include <commctrl.h>
#include <uxtheme.h>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace rty::app {

static const UINT WM_PICKER_DONE = WM_APP + 3;      ///< wParam: OK pressed, lParam: picker id
static const UINT WM_OUTPUTS_REFRESH = WM_APP + 4;  ///< the router changed: refill the Outputs list
static const int FONT_COMBO_ID = 100;               ///< the font list's control id
static const int INT_EDIT_ID = 200;                 ///< + index into INT_FIELDS
static const int COLOR_BUTTON_ID = 300;             ///< + index into COLOR_FIELDS
static const int BOOL_CHECK_ID = 350;               ///< + index into BOOL_FIELDS
/// The Settings page's names for render::COLOR_FIELDS, also the picker's title.
static const wchar_t* const COLOR_LABELS[] = {L"Text color", L"Background color", L"Text border color",
                                              L"Background border color"};
static_assert(std::size(COLOR_LABELS) == std::size(rty::render::COLOR_FIELDS));
static SettingsWindow* s_instance = nullptr;  ///< the one window, for its pages' background
static const wchar_t ARROW[] = L" \u203a ";   ///< between a page's title and its sub-page's: "Plugins › VRChat"

/// The Windows "Choose your app mode" setting: dark when AppsUseLightTheme is 0.
/// @return True if apps should be dark.
static bool system_prefers_dark() {
    DWORD light = 1, size = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light == 0;
}

/// EnumFontFamiliesExW's callback: collects the font names, without the vertical ('@') variants.
/// @param lf The font.
/// @param tm Its metrics, unused.
/// @param type Its type, unused.
/// @param fonts The std::set<std::wstring> to add to.
/// @return 1, to go on.
static int CALLBACK add_font(const LOGFONTW* lf, const TEXTMETRICW* tm, DWORD type, LPARAM fonts) {
    if (lf->lfFaceName[0] != L'@') ((std::set<std::wstring>*)fonts)->insert(lf->lfFaceName);  // '@': vertical variants
    return 1;
}

/// ASCII lower case.
/// @param s The text.
/// @return It in lower case.
static std::string lower(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

SettingsWindow::SettingsWindow(HINSTANCE inst, render::Style& style, std::function<void()> on_style_changed,
                               const logging::Logger& parent)
    : log_("Settings", parent), inst_(inst), style_(style), on_style_changed_(std::move(on_style_changed)) {
    INITCOMMONCONTROLSEX icc{sizeof icc, ICC_UPDOWN_CLASS | ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&icc);

    WNDCLASSW wc{};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = wnd_proc;
    wc.lpszClassName = L"rty-settings";
    RegisterClassW(&wc);
    wc.lpfnWndProc = page_proc;
    wc.lpszClassName = L"rty-settings-page";
    RegisterClassW(&wc);
    ui_font_ = fonts_.text;
    s_instance = this;

    wnd_ = CreateWindowExW(0, L"rty-settings", L"R-TP0", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, px(1000),
                           px(720), nullptr, nullptr, inst, this);
    set_app_icon(wnd_);
    nav_ = make_nav(wnd_, inst, fonts_);
    // Pages are the window's children, beside the navigation, so their notifications reach wnd_proc.
    auto page = [&] {
        return CreateWindowExW(WS_EX_CONTROLPARENT, L"rty-settings-page", L"", WS_CHILD, 0, 0, 0, 0, wnd_, nullptr,
                               inst, nullptr);
    };
    settings_page_ = page();
    outputs_page_ = page();
    outputs_list_ = CreateWindowExW(0, WC_LISTVIEWW, L"Outputs",
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                    0, 0, 0, 0, outputs_page_, nullptr, inst, nullptr);
    SendMessageW(outputs_list_, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    ListView_SetExtendedListViewStyle(outputs_list_, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    const wchar_t* const columns[] = {L"Output", L"Version", L"Status"};
    const int widths[] = {220, 120, 300};
    for (int i = 0; i < 3; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = (LPWSTR)columns[i];
        col.cx = px(widths[i]);
        ListView_InsertColumn(outputs_list_, i, &col);
    }

    SetWindowSubclass(outputs_list_, list_proc, 0, (DWORD_PTR)this);
    build_settings_page(inst);
    apply_theme();
    sync_settings();
    rebuild_nav();
    layout();
}

SettingsWindow::~SettingsWindow() {
    picker_.reset();
    home_.reset();  // before the plugin pages it shows
    s_instance = nullptr;
    DestroyWindow(wnd_);
    DeleteObject(bg_brush_);
    DeleteObject(field_brush_);
}

void SettingsWindow::build_settings_page(HINSTANCE inst) {
    const int label_w = px(170), control_w = px(260), row_h = px(36), x0 = px(16), y0 = px(16);
    auto label = [&](const wchar_t* text, int row) {
        HWND h = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, x0, y0 + row * row_h,
                                 label_w, px(24), settings_page_, nullptr, inst, nullptr);
        SendMessageW(h, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    };

    label(L"Font", 0);
    font_combo_ = CreateWindowExW(0, WC_COMBOBOXW, L"",
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST, x0 + label_w, y0,
                                  control_w, px(400), settings_page_, (HMENU)(INT_PTR)FONT_COMBO_ID, inst, nullptr);
    SendMessageW(font_combo_, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    std::set<std::wstring> fonts;
    LOGFONTW query{};
    query.lfCharSet = DEFAULT_CHARSET;
    HDC dc = GetDC(nullptr);
    EnumFontFamiliesExW(dc, &query, add_font, (LPARAM)&fonts, 0);
    ReleaseDC(nullptr, dc);
    for (auto& f : fonts) SendMessageW(font_combo_, CB_ADDSTRING, 0, (LPARAM)f.c_str());

    const wchar_t* const labels[] = {L"Font size (pt)",        L"Line spacing (%)",       L"Paragraph spacing (px)",
                                     L"Sentences kept",        L"Linger (ms, 0 = never)", L"Text border width (px)",
                                     L"Background border (px)"};
    static_assert(std::size(labels) == std::size(render::INT_FIELDS));
    for (size_t i = 0; i < std::size(render::INT_FIELDS); ++i) {
        int row = (int)i + 1;
        label(labels[i], row);
        IntControl& c = ints_[i];
        c.field = &render::INT_FIELDS[i];
        c.edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER,
                                 x0 + label_w, y0 + row * row_h, px(90), px(24), settings_page_,
                                 (HMENU)(INT_PTR)(INT_EDIT_ID + i), inst, nullptr);
        SendMessageW(c.edit, WM_SETFONT, (WPARAM)ui_font_, FALSE);
        c.spin =
            CreateWindowExW(0, UPDOWN_CLASSW, nullptr,
                            WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
                            0, 0, 0, 0, settings_page_, nullptr, inst, nullptr);
        SendMessageW(c.spin, UDM_SETBUDDY, (WPARAM)c.edit, 0);
        SendMessageW(c.spin, UDM_SETRANGE32, c.field->min, c.field->max);
    }

    for (size_t i = 0; i < std::size(render::COLOR_FIELDS); ++i) {
        int row = (int)(std::size(render::INT_FIELDS) + i) + 1;
        label(COLOR_LABELS[i], row);
        ColorControl& c = colors_[i];
        c.field = &render::COLOR_FIELDS[i];
        c.swatch = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, x0 + label_w,
                                   y0 + row * row_h, px(48), px(24), settings_page_, nullptr, inst, nullptr);
        c.button = CreateWindowExW(0, L"BUTTON", L"Change\u2026", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                   x0 + label_w + px(56), y0 + row * row_h, px(90), px(24), settings_page_,
                                   (HMENU)(INT_PTR)(COLOR_BUTTON_ID + i), inst, nullptr);
        SendMessageW(c.button, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    }

    const wchar_t* const bool_labels[] = {L"Text border", L"Background border"};
    static_assert(std::size(bool_labels) == std::size(render::BOOL_FIELDS));
    for (size_t i = 0; i < std::size(render::BOOL_FIELDS); ++i) {
        int row = (int)(std::size(render::INT_FIELDS) + std::size(render::COLOR_FIELDS) + i) + 1;
        label(bool_labels[i], row);
        bools_[i].field = &render::BOOL_FIELDS[i];
        // Its text is its name for screen readers, cut off by the box's width: themed checkboxes ignore the dark
        // text color, the label beside it shows the name.
        bools_[i].check =
            CreateWindowExW(0, L"BUTTON", bool_labels[i], WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                            x0 + label_w, y0 + row * row_h, check_width(), px(24), settings_page_,
                            (HMENU)(INT_PTR)(BOOL_CHECK_ID + i), inst, nullptr);
    }
}

void SettingsWindow::sync_settings() {
    syncing_ = true;
    SendMessageW(font_combo_, CB_SETCURSEL,
                 SendMessageW(font_combo_, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)style_.font.c_str()), 0);
    for (auto& c : ints_) SetWindowTextW(c.edit, std::to_wstring(style_.*c.field->field).c_str());
    for (auto& c : colors_) InvalidateRect(c.swatch, nullptr, TRUE);
    for (auto& c : bools_) SendMessageW(c.check, BM_SETCHECK, style_.*c.field->field ? BST_CHECKED : BST_UNCHECKED, 0);
    syncing_ = false;
}

/// Opens our picker for c; one picker at a time, so an open one is cancelled first.
/// @param c The color control.
void SettingsWindow::pick_color(ColorControl& c) {
    open_picker(
        COLOR_LABELS[&c - colors_], style_.*c.field->field,
        [this, &c](color::Rgba color) { apply_color(c, color, false); },  // live, while dragging
        [this, &c](bool ok) {
            std::string value = color::format(style_.*c.field->field);
            if (ok) LOG_INFO(log_, "style %s = %s", c.field->key, value.c_str());
            return std::string(c.field->key) + "=" + value;
        });
}

/// Opens the color picker. One picker at a time: an open one is cancelled first.
/// @param title The picker's title.
/// @param initial The color it starts at.
/// @param live Called with each color while the user picks.
/// @param done Called when it closes, with true for OK; returns the line to log and the IPC reply.
void SettingsWindow::open_picker(const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
                                 std::function<std::string(bool)> done) {
    if (picker_) {
        picker_->finish(false);
        picker_.reset();
        picker_done_(false);
    }
    int id = ++picker_id_;
    picker_done_ = std::move(done);
    picker_ = std::make_unique<ColorPicker>(
        inst_, wnd_, title, initial, theme(), std::move(live),
        [this, id](bool ok) { PostMessageW(wnd_, WM_PICKER_DONE, ok, id); }, log_);
}

/// Finds the "input" page, for Speech model's cards.
/// @param pages The plugin pages.
/// @return It, or nullptr.
static PluginPage* input_page(std::vector<std::unique_ptr<PluginPage>>& pages) {
    for (auto& p : pages)
        if (p->plugin() == "input") return p.get();
    return nullptr;
}

void SettingsWindow::add_plugin_page(const std::string& plugin, const plugins::SettingsPage& page,
                                     const std::vector<ModelCard>& models) {
    std::function<void(Page&, bool)> extra;
    if (!models.empty() && !models_) {  // the first engine's page is Speech model
        models_ = std::make_unique<ModelCards>(models, model_source, [this] { return input_page(plugin_pages_); });
        model_engine_ = plugin;
        extra = [this](Page& view, bool advanced) { models_->add(view, advanced); };
    }
    plugin_pages_.push_back(std::make_unique<PluginPage>(
        inst_, wnd_, fonts_, palette_, plugin, page,
        [this](const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
               std::function<std::string(bool)> done) { open_picker(title, initial, live, done); },
        log_, extra, extra && models_->has_more()));
    apply_theme();
    rebuild_nav();
    layout();
    LOG_INFO(log_, "added the settings page \"%s\" of %s", page.title.c_str(), plugin.c_str());
}

void SettingsWindow::add_model_page(const std::string& plugin, const std::vector<ModelCard>& models) {
    if (models.empty() || models_) return;
    models_ = std::make_unique<ModelCards>(models, model_source, [this] { return input_page(plugin_pages_); });
    model_engine_ = plugin;
    model_view_ = std::make_unique<Page>(inst_, wnd_, fonts_, palette_);
    models_->add(*model_view_, false);
    if (models_->has_more()) {
        model_view_->advanced_row(advanced_text({L"More models"}));
        models_->add(*model_view_, true);
    }
    apply_theme();
    rebuild_nav();
    layout();
}

void SettingsWindow::clear_plugin_pages() {
    if (picker_) {  // it may be picking a plugin's color: its callbacks are about to go
        picker_->finish(false);
        picker_.reset();
    }
    home_.reset();  // it follows the pages about to go
    models_.reset();
    model_view_.reset();
    model_engine_.clear();
    plugin_pages_.clear();
    rebuild_nav();  // a plugin's page was shown: the first row is
}

void SettingsWindow::set_outputs(outputs::Router* router) {
    outputs_ = router;
    refresh_outputs();
}

void SettingsWindow::refresh_outputs() {
    syncing_ = true;  // checkbox changes made here aren't the user's
    ListView_DeleteAllItems(outputs_list_);
    for (size_t i = 0; outputs_ && i < outputs_->rows().size(); ++i) {
        const auto& row = outputs_->rows()[i];
        std::wstring name = widen(row.name), version = widen(row.version), status = widen(row.status);
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = (int)i;
        item.pszText = name.data();
        ListView_InsertItem(outputs_list_, &item);
        ListView_SetItemText(outputs_list_, (int)i, 1, version.data());
        ListView_SetItemText(outputs_list_, (int)i, 2, status.data());
        ListView_SetCheckState(outputs_list_, (int)i, row.running);
    }
    syncing_ = false;
    if (plugins_) plugins_->refresh(outputs_ ? outputs_->rows() : std::vector<outputs::Router::Row>{});
}

std::string SettingsWindow::output_command(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string name = arg.substr(0, sp), state = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (!outputs_ || (state != "on" && state != "off")) return "err usage: output <name> on|off";
    for (size_t i = 0; i < outputs_->rows().size(); ++i) {
        if (outputs_->rows()[i].name != name) continue;
        ListView_SetCheckState(outputs_list_, (int)i, state == "on");  // notifies, as the user's click does
        const auto& row = outputs_->rows()[i];
        return std::string(row.running == (state == "on") ? "ok " : "err ") + name + " " + row.status;
    }
    return "err no output named " + name;
}

std::vector<std::string> SettingsWindow::plain_settings() const {
    using T = plugins::Field::Type;
    std::vector<std::string> out;
    for (auto& p : plugin_pages_)
        for (auto& f : p->page().fields) {
            if (f.type == T::Text || f.type == T::Folder || f.type == T::File || f.key == "source") continue;
            std::string v;
            if (p->get(f.key, v)) out.push_back(p->plugin() + "." + f.key + "=" + v);
        }
    return out;
}

void SettingsWindow::set_about(AboutPage::Setup setup) {
    setup.run_setup = [this] {
        if (on_run_setup) on_run_setup();
    };
    about_ = std::make_unique<AboutPage>(inst_, wnd_, fonts_, palette_, std::move(setup));
    rebuild_nav();
    layout();
}

void SettingsWindow::set_plugins(PluginsPage::Setup setup) {
    setup.page_of = [this](const std::string& plugin) {
        for (auto& p : plugin_pages_)
            if (p->plugin() == plugin) return lower(p->title());
        return std::string();
    };
    setup.go = [this](const std::string& page) { select_page(page); };
    setup.switch_output = [this](const std::string& output, bool on) {
        if (!outputs_) return;
        outputs_->set_enabled(output, on);
        refresh_outputs();
    };
    plugins_ = std::make_unique<PluginsPage>(inst_, wnd_, fonts_, palette_, std::move(setup));
    refresh_outputs();
    rebuild_nav();
    layout();
}

std::string SettingsWindow::page_rows(const std::string& plugin) {
    if ((plugin == "home" && home_) || (plugin == "speech model" && model_view_)) {
        std::string out = "ok";
        for (auto& row : plugin == "home" ? home_->describe() : model_view_->describe())
            out += (out == "ok" ? " " : " | ") + row;
        return out;
    }
    for (auto& p : plugin_pages_) {
        if (p->plugin() != (plugin == "speech model" ? model_engine_ : plugin)) continue;
        std::string out = "ok";
        for (auto& row : p->describe()) out += (out == "ok" ? " " : " | ") + row;
        return out;
    }
    return "err no settings page for plugin " + plugin;
}

std::string SettingsWindow::capture_keys(const std::string& arg) {
    size_t sp = arg.find(' ');
    if (sp == std::string::npos) return "err usage: keys <plugin> <key>";
    std::string button;
    for (auto& p : plugin_pages_)
        if (p->plugin() == arg.substr(0, sp))
            return p->capture_keys(arg.substr(sp + 1), button) ? "ok capturing button=" + button
                                                               : "err no shortcut " + arg.substr(sp + 1);
    return "err no settings page for plugin " + arg.substr(0, sp);
}

std::string SettingsWindow::advanced(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string plugin = arg.substr(0, sp), on = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (!on.empty() && on != "on" && on != "off" && on != "bottom")
        return "err usage: advanced <plugin> [on|off|bottom]";
    for (auto& p : plugin_pages_) {
        if (p->plugin() != plugin) continue;
        if (!p->has_advanced()) return "err " + plugin + " has no advanced settings";
        if (on == "bottom")
            p->scroll_to_bottom();
        else if (!on.empty())
            p->set_advanced(on == "on");
        return std::string("ok advanced=") + (p->advanced() ? "on" : "off");
    }
    return "err no settings page for plugin " + plugin;
}

bool SettingsWindow::set_choices(const std::string& plugin, const std::string& key,
                                 const std::vector<std::string>& choices, const std::vector<std::string>& labels) {
    for (auto& p : plugin_pages_)
        if (p->plugin() == plugin) return p->set_choices(key, choices, labels);
    return false;
}

std::string SettingsWindow::plugin_setting(const std::string& arg) {
    size_t sp = arg.find(' '), sp2 = sp == std::string::npos ? sp : arg.find(' ', sp + 1);
    if (sp == std::string::npos) return "err usage: plugin-setting <plugin> <key> [value]";
    std::string plugin = arg.substr(0, sp), key = arg.substr(sp + 1, sp2 - sp - 1);
    for (auto& p : plugin_pages_) {
        if (p->plugin() != plugin) continue;
        std::string value, why;
        if (!p->get(key, value)) return "err no field " + key;
        if (sp2 != std::string::npos && !p->set(key, arg.substr(sp2 + 1), why)) return "err " + key + " " + why;
        p->get(key, value);
        return "ok " + key + "=" + value;
    }
    return "err no settings page for plugin " + plugin;
}

std::string SettingsWindow::plugin_field(const std::string& arg) {
    size_t sp = arg.find(' ');
    if (sp == std::string::npos) return "err usage: plugin-field <plugin> <key>";
    std::string plugin = arg.substr(0, sp), key = arg.substr(sp + 1);
    for (auto& p : plugin_pages_) {
        if (p->plugin() != plugin) continue;
        const plugins::Field* f = p->field(key);
        if (!f) return "err no field " + key;
        static const char* const TYPES[] = {"text", "int", "bool", "choice", "color", "hotkey", "folder", "file"};
        auto join = [](const std::vector<std::string>& v) {
            std::string out;
            for (auto& s : v) out += (out.empty() ? "" : ";") + s;
            return out;
        };
        return "ok type=" + std::string(TYPES[(int)f->type]) + " | label=" + f->label +
               " | description=" + f->description + " | group=" + f->group + " | unit=" + f->unit +
               " | style=" + (f->style == plugins::Field::Style::Slider ? "slider" : "number") +
               " | depends_on=" + f->depends_on + " | primary=" + (f->primary ? "1" : "0") +
               " | advanced=" + (f->advanced ? "1" : "0") + " | choices=" + join(f->choices) +
               " | labels=" + join(f->choice_labels) + " | filter=" + f->filter;
    }
    return "err no settings page for plugin " + plugin;
}

void SettingsWindow::apply_color(ColorControl& c, color::Rgba color, bool announce) {
    style_.*c.field->field = color;
    InvalidateRect(c.swatch, nullptr, TRUE);
    if (announce) LOG_INFO(log_, "style %s = %s", c.field->key, color::format(color).c_str());
    on_style_changed_();
}

std::string SettingsWindow::picker_command(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string verb = arg.substr(0, sp), rest = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (verb == "open") {
        for (auto& c : colors_) {
            if (rest != c.field->key) continue;
            pick_color(c);
            return "ok picker=" + rest;
        }
        std::string keys;
        for (auto& f : render::COLOR_FIELDS) keys += (keys.empty() ? "" : "|") + std::string(f.key);
        return "err usage: picker open <" + keys + ">";
    }
    if (!picker_) return "err no picker open";
    if (verb == "state") return "ok " + picker_->state();
    if (verb == "mode") {
        if (!rest.empty() && !picker_->set_mode(rest)) return "err usage: picker mode [hsv|hsl|rgb]";
        return "ok mode=" + picker_->mode();
    }
    if (verb == "type") {
        size_t sp2 = rest.find(' ');
        if (sp2 == std::string::npos || !picker_->type(rest.substr(0, sp2), rest.substr(sp2 + 1)))
            return "err usage: picker type <field of this mode|a|hex> <text>";
        return "ok " + picker_->state();
    }
    if (verb == "click") {
        int x, y;
        if (sscanf(rest.c_str(), "%d %d", &x, &y) != 2) return "err usage: picker click <x> <y>";
        picker_->click(x, y);
        return "ok " + picker_->state();
    }
    if (verb == "ok" || verb == "cancel") {
        picker_->finish(verb == "ok");
        picker_.reset();  // safe here: we're not inside the picker's window procedure
        return "ok " + picker_done_(verb == "ok");
    }
    return "err usage: picker open|mode|type|click|state|ok|cancel";
}

void SettingsWindow::on_command(WORD code, HWND control) {
    if (syncing_) return;
    if (control == font_combo_ && code == CBN_SELCHANGE) {
        wchar_t name[LF_FACESIZE] = L"";
        int sel = (int)SendMessageW(font_combo_, CB_GETCURSEL, 0, 0);
        if (sel < 0 || SendMessageW(font_combo_, CB_GETLBTEXTLEN, sel, 0) >= LF_FACESIZE) return;
        SendMessageW(font_combo_, CB_GETLBTEXT, sel, (LPARAM)name);
        style_.font = name;
        LOG_INFO(log_, "style font = %s", narrow(style_.font).c_str());
        on_style_changed_();
        return;
    }
    for (auto& c : colors_)
        if (control == c.button && code == BN_CLICKED) return pick_color(c);
    for (auto& c : bools_) {
        if (control != c.check || code != BN_CLICKED) continue;
        style_.*c.field->field = SendMessageW(c.check, BM_GETCHECK, 0, 0) == BST_CHECKED;
        LOG_INFO(log_, "style %s = %s", c.field->key, style_.*c.field->field ? "true" : "false");
        return on_style_changed_();
    }
    if (code != EN_CHANGE) return;
    for (auto& c : ints_) {
        if (control != c.edit) continue;
        wchar_t text[16] = L"";
        GetWindowTextW(c.edit, text, 16);
        wchar_t* end;
        long v = wcstol(text, &end, 10);
        // Out of range or half-typed: wait for a valid number, keep the current style.
        if (*end || end == text || v < c.field->min || v > c.field->max) return;
        if (style_.*c.field->field == v) return;
        style_.*c.field->field = (int)v;
        LOG_INFO(log_, "style %s = %ld", c.field->key, v);
        on_style_changed_();
    }
}

bool SettingsWindow::set_theme(const std::string& id) {
    if (id != "system" && !presets::find(themes_, id)) return false;
    theme_id_ = id;
    apply_theme();
    return true;
}

void SettingsWindow::apply_theme() {
    const presets::Preset* picked = presets::find(themes_, theme_id_);
    if (!picked) picked = presets::find(themes_, system_prefers_dark() ? "dark" : "light");  // "system"
    // "From the theme" follows the theme, unless the user changed a detail since (then it's their own style).
    bool follow = !theme_preset_.name.empty() && subtitle_style_id_ == "theme" &&
                  presets::style_matches(theme_preset_.ini, "subtitle", style_);
    theme_preset_ = presets::resolved(*picked);
    if (follow && !presets::style_matches(theme_preset_.ini, "subtitle", style_)) {
        std::vector<std::string> problems;
        presets::apply_style(theme_preset_.ini, "subtitle", style_, problems);
        for (auto& p : problems) LOG_WARN(log_, "theme %s: subtitle %s", theme_preset_.id.c_str(), p.c_str());
        sync_settings();
        on_style_changed_();
    }
    palette_ = palette(theme_preset_);
    dark_ = palette_.dark;
    text_rgb_ = palette_.text;
    bg_rgb_ = palette_.bg;
    field_rgb_ = palette_.field;
    DeleteObject(bg_brush_);
    DeleteObject(field_brush_);
    bg_brush_ = CreateSolidBrush(bg_rgb_);
    field_brush_ = CreateSolidBrush(field_rgb_);

    style_frame(wnd_, palette_);
    // Windows' own dark variants of the control styles; nullptr puts back the default.
    const wchar_t* explorer = dark_ ? L"DarkMode_Explorer" : nullptr;
    const wchar_t* cfd = dark_ ? L"DarkMode_CFD" : nullptr;
    SetWindowTheme(nav_, explorer, nullptr);
    SetWindowTheme(outputs_list_, explorer, nullptr);
    SetWindowTheme(ListView_GetHeader(outputs_list_), dark_ ? L"DarkMode_ItemsView" : nullptr, nullptr);
    ListView_SetBkColor(outputs_list_, bg_rgb_);
    ListView_SetTextBkColor(outputs_list_, bg_rgb_);
    ListView_SetTextColor(outputs_list_, text_rgb_);
    SetWindowTheme(font_combo_, cfd, nullptr);
    for (auto& c : ints_) {
        SetWindowTheme(c.edit, cfd, nullptr);
        SetWindowTheme(c.spin, explorer, nullptr);
    }
    for (auto& c : colors_) SetWindowTheme(c.button, explorer, nullptr);
    for (auto& c : bools_) SetWindowTheme(c.check, explorer, nullptr);
    for (auto& p : plugin_pages_) p->set_palette(palette_);
    if (home_) home_->set_palette(palette_);
    if (model_view_) model_view_->set_palette(palette_);
    if (about_) about_->set_palette(palette_);
    if (plugins_) plugins_->set_palette(palette_);
    if (picker_) picker_->set_theme(theme());

    SetWindowPos(wnd_, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
    if (on_theme) on_theme(palette_);
    if (on_theme_preset) on_theme_preset(theme_preset_);
    LOG_INFO(log_, "theme %s (%s, %s)%s", theme_preset_.name.c_str(), theme_id_.c_str(), dark_ ? "dark" : "light",
             palette_.high_contrast ? ", high contrast" : "");
}

std::vector<std::pair<std::string, std::string>> SettingsWindow::subtitle_styles() const {
    std::vector<std::pair<std::string, std::string>> out{{"theme", "From the theme"}};
    for (auto& p : presets::builtin_styles()) out.push_back({p.id, p.name});
    if (subtitle_style() == "custom") out.push_back({"custom", "Custom"});
    return out;
}

bool SettingsWindow::set_subtitle_style(const std::string& id) {
    const presets::Preset* p = id == "theme" ? &theme_preset_ : presets::find(presets::builtin_styles(), id);
    if (!p) return false;
    std::vector<std::string> problems;
    presets::apply_style(p->ini, "subtitle", style_, problems);
    for (auto& line : problems) LOG_WARN(log_, "subtitle style %s: %s", id.c_str(), line.c_str());
    subtitle_style_id_ = id;
    sync_settings();
    on_style_changed_();
    if (on_subtitle_style) on_subtitle_style(id);
    LOG_INFO(log_, "subtitle style %s", id.c_str());
    return true;
}

std::string SettingsWindow::subtitle_style() const {
    const presets::Preset* p =
        subtitle_style_id_ == "theme" ? &theme_preset_ : presets::find(presets::builtin_styles(), subtitle_style_id_);
    return p && presets::style_matches(p->ini, "subtitle", style_) ? subtitle_style_id_ : "custom";
}

HBITMAP SettingsWindow::preview(int width, int height, const wchar_t* text) const {
    render::Style s = style_;
    s.scale = (float)px(100) / 100;  // the screen's scaling, as the subtitle has it
    return render::preview(s, width, height, 0.6f, text).bitmap;
}

LRESULT SettingsWindow::color_control(HDC dc, bool field) {
    SetTextColor(dc, text_rgb_);
    SetBkColor(dc, field ? field_rgb_ : bg_rgb_);
    return (LRESULT)(field ? field_brush_ : bg_brush_);
}

/// The list's header reports its drawing to the list, not to us: its dark style keeps dark text unless set here.
/// @subclassproc
LRESULT CALLBACK SettingsWindow::list_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    auto* self = (SettingsWindow*)ref;
    if (msg == WM_NOTIFY && ((NMHDR*)lp)->code == NM_CUSTOMDRAW && self->dark_) {
        auto* draw = (NMCUSTOMDRAW*)lp;
        if (draw->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if (draw->dwDrawStage == CDDS_ITEMPREPAINT) {
            SetTextColor(draw->hdc, self->text_rgb_);
            return CDRF_DODEFAULT;
        }
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

void SettingsWindow::layout() {
    RECT rc;
    GetClientRect(wnd_, &rc);
    MoveWindow(nav_, px(8), px(8), nav_width(), rc.bottom - px(16), TRUE);
    int x = px(8) + nav_width() + px(16), y = px(72), w = rc.right - x - px(8), h = rc.bottom - y;
    for (auto& e : nav_entries_) SetWindowPos(e.page, HWND_TOP, x, y, w, h, SWP_NOACTIVATE);
    MoveWindow(outputs_list_, 0, 0, w - px(16), h - px(16), TRUE);
    RECT title = {x, 0, rc.right, y};
    InvalidateRect(wnd_, &title, TRUE);
}

void SettingsWindow::rebuild_nav() {
    int sel = (int)SendMessageW(nav_, LB_GETCURSEL, 0, 0);
    HWND shown = sel >= 0 && sel < (int)nav_entries_.size() ? nav_entries_[sel].page : nullptr;
    auto plugin_page = [&](const char* plugin) -> HWND {
        for (auto& p : plugin_pages_)
            if (p->plugin() == plugin) return p->hwnd();
        return nullptr;
    };
    nav_entries_.clear();
    // Home shows the "input" page's fields and the engine's languages: made again as the pages it shows come.
    home_.reset();
    auto find = [this](const std::string& plugin) -> PluginPage* {
        for (auto& q : plugin_pages_)
            if (q->plugin() == plugin) return q.get();
        return nullptr;
    };
    if (PluginPage* input = find("input")) {
        home_ = std::make_unique<HomePage>(
            inst_, wnd_, fonts_, palette_, *input, find, [this](const std::string& page) { select_page(page); },
            [this](const std::string& id) {
                if (on_setup) on_setup(id);
            });
        auto home = input->on_update;  // Home's; Speech model follows the same changes
        input->on_update = [this, home](const std::string& key) {
            if (home) home(key);
            if (models_) models_->refresh();
        };
        if (models_) models_->refresh();
    }
    PluginPage* engine = model_engine_.empty() ? nullptr : find(model_engine_);
    auto add = [&](const std::wstring& name, wchar_t icon, HWND page, const wchar_t* under = nullptr) {
        if (page) nav_entries_.push_back({name, under ? under + std::wstring(ARROW) + name : name, icon, page});
    };
    // Issue #54's order. Until its pages are built (#79), today's pages stand under the new names.
    add(L"Home", 0xE80F, home_ ? home_->hwnd() : nullptr);
    add(L"Speech detection", 0, plugin_page("listening"), L"Home");
    add(L"Subtitles", 0xE8F2, settings_page_);
    add(L"Where subtitles go", 0xE72A, outputs_page_);
    // shortcut: one engine's page is Speech model; a second engine needs the Engine choice back on it.
    add(L"Speech model", 0xE720, engine ? engine->hwnd() : model_view_ ? model_view_->hwnd() : nullptr);
    add(L"Shortcuts", 0xE765, plugin_page("shortcuts"));
    add(L"Plugins", 0xEA86, plugins_ ? plugins_->hwnd() : nullptr);
    for (auto& p : plugin_pages_) {
        const std::string& n = p->plugin();
        if (n != "input" && n != "listening" && n != model_engine_ && n != "shortcuts")
            add(widen(p->title()), 0, p->hwnd(), L"Plugins");
    }
    add(L"About and help", 0xE946, about_ ? about_->hwnd() : nullptr);

    SendMessageW(nav_, WM_SETREDRAW, FALSE, 0);
    SendMessageW(nav_, LB_RESETCONTENT, 0, 0);
    int keep = 0;
    for (size_t i = 0; i < nav_entries_.size(); ++i) {
        SendMessageW(nav_, LB_ADDSTRING, 0, (LPARAM)nav_entries_[i].name.c_str());
        if (nav_entries_[i].page == shown) keep = (int)i;
    }
    SendMessageW(nav_, WM_SETREDRAW, TRUE, 0);
    SendMessageW(nav_, LB_SETCURSEL, keep, 0);
    InvalidateRect(nav_, nullptr, TRUE);
    show_page(keep);
}

void SettingsWindow::show_page(int index) {
    for (auto& w : {settings_page_, outputs_page_}) ShowWindow(w, SW_HIDE);
    if (about_) ShowWindow(about_->hwnd(), SW_HIDE);
    if (plugins_) {
        ShowWindow(plugins_->hwnd(), SW_HIDE);
        // Never stale when shown: the outputs may have been switched from the tray, a shortcut or IPC.
        if (index >= 0 && index < (int)nav_entries_.size() && nav_entries_[index].page == plugins_->hwnd() && outputs_)
            plugins_->refresh(outputs_->rows());
    }
    for (auto& p : plugin_pages_) ShowWindow(p->hwnd(), SW_HIDE);
    if (home_) ShowWindow(home_->hwnd(), SW_HIDE);
    if (model_view_) ShowWindow(model_view_->hwnd(), SW_HIDE);
    if (index >= 0 && index < (int)nav_entries_.size()) {
        if (home_ && nav_entries_[index].page == home_->hwnd()) home_->refresh();  // a setup changed meanwhile
        ShowWindow(nav_entries_[index].page, SW_SHOW);
    }
    layout();  // a page just added hasn't been placed yet; this also repaints the title
}

void SettingsWindow::set_visible(bool visible) {
    ShowWindow(wnd_, visible ? SW_SHOW : SW_HIDE);
    if (on_visible) on_visible(visible);
    if (!visible) return;
    SetForegroundWindow(wnd_);  // allowed: we're handling our own hotkey, the tray or IPC
    SetFocus(nav_);             // the keyboard starts in the navigation
    // Focus cues (the nav's ring) start hidden, as in Windows' own windows; a key press shows them (translate()).
    SendMessageW(wnd_, WM_CHANGEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);
    InvalidateRect(nav_, nullptr, FALSE);
}

bool SettingsWindow::visible() const { return IsWindowVisible(wnd_); }

bool SettingsWindow::focus_cues() const { return !(SendMessageW(wnd_, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS); }

void SettingsWindow::press(UINT vk) {
    HWND focus = GetFocus();
    MSG msg{focus && (focus == wnd_ || IsChild(wnd_, focus)) ? focus : nav_, WM_KEYDOWN, vk, 1};
    if (!translate(msg)) DispatchMessageW(&msg);  // as the message loop does, but now: IPC replies come first
}

bool SettingsWindow::select_page(const std::string& name) {
    for (size_t i = 0; i < nav_entries_.size(); ++i) {
        if (lower(narrow(nav_entries_[i].name)) != lower(name)) continue;
        SendMessageW(nav_, LB_SETCURSEL, i, 0);  // doesn't notify, as a click would
        show_page((int)i);
        return true;
    }
    return false;
}

std::string SettingsWindow::page() const {
    int sel = (int)SendMessageW(nav_, LB_GETCURSEL, 0, 0);
    return sel >= 0 && sel < (int)nav_entries_.size() ? lower(narrow(nav_entries_[sel].name)) : "";
}

std::vector<std::string> SettingsWindow::page_names() const {
    std::vector<std::string> out;
    for (auto& e : nav_entries_) out.push_back(lower(narrow(e.name)));
    return out;
}

void SettingsWindow::step_page(int step) {
    int n = (int)nav_entries_.size();
    if (n == 0) return;
    int sel = ((int)SendMessageW(nav_, LB_GETCURSEL, 0, 0) + step + n) % n;
    SendMessageW(nav_, LB_SETCURSEL, sel, 0);
    show_page(sel);
}

bool SettingsWindow::translate(MSG& msg) {
    if (!IsWindowVisible(wnd_) || (msg.hwnd != wnd_ && !IsChild(wnd_, msg.hwnd))) return false;
    // Keyboard use shows the focus cues (arrows in the nav included).
    if (msg.message == WM_KEYDOWN && (SendMessageW(wnd_, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
        SendMessageW(wnd_, WM_CHANGEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);
        InvalidateRect(nav_, nullptr, FALSE);
    }
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_TAB && GetKeyState(VK_CONTROL) < 0) {
        step_page(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
        return true;
    }
    return IsDialogMessageW(wnd_, &msg);  // Tab and Shift+Tab between controls, arrows in the navigation
}

bool SettingsWindow::control_text(const std::string& key, std::string& out) const {
    HWND h = key == "font" ? font_combo_ : nullptr;
    for (auto& c : ints_)
        if (key == c.field->key) h = c.edit;
    for (auto& c : colors_) {
        if (key != c.field->key) continue;
        out = color::format(style_.*c.field->field);
        return true;
    }
    for (auto& c : bools_) {
        if (key != c.field->key) continue;
        out = SendMessageW(c.check, BM_GETCHECK, 0, 0) == BST_CHECKED ? "true" : "false";
        return true;
    }
    if (!h) return false;
    std::wstring text(GetWindowTextLengthW(h), L'\0');
    GetWindowTextW(h, text.data(), (int)text.size() + 1);
    out = narrow(text);
    return true;
}

bool SettingsWindow::set_control_text(const std::string& key, const std::string& text) {
    if (key == "font") {
        int sel = (int)SendMessageW(font_combo_, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)widen(text).c_str());
        if (sel < 0) return false;
        SendMessageW(font_combo_, CB_SETCURSEL, sel, 0);
        on_command(CBN_SELCHANGE, font_combo_);  // CB_SETCURSEL doesn't notify, a user's pick does
        return true;
    }
    for (auto& c : ints_) {
        if (key != c.field->key) continue;
        SetWindowTextW(c.edit, widen(text).c_str());  // sends EN_CHANGE, as typing would
        return true;
    }
    for (auto& c : colors_) {
        color::Rgba color;
        if (key != c.field->key) continue;
        if (!color::parse(text, color)) return false;
        apply_color(c, color, true);  // what the picker does when the user clicks OK
        return true;
    }
    for (auto& c : bools_) {
        if (key != c.field->key) continue;
        if (text != "true" && text != "false") return false;
        SendMessageW(c.check, BM_SETCHECK, text == "true" ? BST_CHECKED : BST_UNCHECKED, 0);
        on_command(BN_CLICKED, c.check);  // BM_SETCHECK doesn't notify, a user's click does
        return true;
    }
    return false;
}

LRESULT CALLBACK SettingsWindow::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* self = (SettingsWindow*)((CREATESTRUCTW*)lp)->lpCreateParams;
        self->wnd_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
    }
    auto* self = (SettingsWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    return self ? self->handle(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

/// Pages pass their children's notifications up to the main window.
/// @wndproc
LRESULT CALLBACK SettingsWindow::page_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND || msg == WM_NOTIFY || msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLOREDIT ||
        msg == WM_CTLCOLORLISTBOX || msg == WM_DRAWITEM)
        return SendMessageW(GetParent(hwnd), msg, wp, lp);
    if (msg == WM_ERASEBKGND && s_instance) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wp, &rc, s_instance->bg_brush_);
        return 1;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT SettingsWindow::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_OUTPUTS_REFRESH:
        refresh_outputs();
        return 0;
    case WM_PICKER_DONE:  // posted by the picker's own buttons; IPC ok/cancel already closed it
        if ((int)lp != picker_id_ || !picker_) return 0;
        picker_.reset();
        picker_done_(wp);
        return 0;
    case WM_DRAWITEM: {  // the navigation and the color swatches
        auto* d = (DRAWITEMSTRUCT*)lp;
        if (d->hwndItem == nav_) {
            bool known = d->itemID < nav_entries_.size();
            draw_nav_item(*d, palette_, fonts_, known ? nav_entries_[d->itemID].icon : 0,
                          known && !nav_entries_[d->itemID].icon);
            return TRUE;
        }
        for (auto& c : colors_)
            if (d->hwndItem == c.swatch) paint_swatch(d->hDC, d->rcItem, style_.*c.field->field, theme());
        return TRUE;
    }
    case WM_SIZE:
        if (nav_) layout();
        return 0;
    case WM_NOTIFY:
        if (((NMHDR*)lp)->hwndFrom == outputs_list_ && ((NMHDR*)lp)->code == LVN_ITEMCHANGED) {
            auto* change = (NMLISTVIEW*)lp;
            bool check_changed =
                (change->uChanged & LVIF_STATE) && ((change->uNewState ^ change->uOldState) & LVIS_STATEIMAGEMASK);
            if (syncing_ || !outputs_ || !check_changed || change->iItem < 0 ||
                change->iItem >= (int)outputs_->rows().size())
                return 0;
            bool on = ListView_GetCheckState(outputs_list_, change->iItem);
            outputs_->set_enabled(outputs_->rows()[change->iItem].name, on);
            PostMessageW(wnd_, WM_OUTPUTS_REFRESH, 0, 0);  // not now: we're inside the list's notification
            return 0;
        }
        return 0;
    case WM_COMMAND:
        if ((HWND)lp == nav_ && HIWORD(wp) == LBN_SELCHANGE) {
            show_page((int)SendMessageW(nav_, LB_GETCURSEL, 0, 0));
            return 0;
        }
        on_command(HIWORD(wp), (HWND)lp);
        return 0;
    case WM_CTLCOLORSTATIC:  // labels and the read-only log: page background
        return color_control((HDC)wp, false);
    case WM_CTLCOLOREDIT:     // number inputs
    case WM_CTLCOLORLISTBOX:  // the font list when it drops down; the navigation is on the window's background
        return color_control((HDC)wp, (HWND)lp != nav_);
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(wnd_, &rc);
        FillRect((HDC)wp, &rc, bg_brush_);
        return 1;
    }
    case WM_PAINT: {  // the page's title, above it
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(wnd_, &ps);
        int sel = (int)SendMessageW(nav_, LB_GETCURSEL, 0, 0);
        if (sel >= 0 && sel < (int)nav_entries_.size()) {
            RECT rc;
            GetClientRect(wnd_, &rc);
            RECT title = {px(8) + nav_width() + px(16), px(12), rc.right - px(8), px(64)};
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, palette_.text);
            HGDIOBJ old = SelectObject(dc, fonts_.title);
            DrawTextW(dc, nav_entries_[sel].title.c_str(), -1, &title,
                      DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
            SelectObject(dc, old);
        }
        EndPaint(wnd_, &ps);
        return 0;
    }
    case WM_GETMINMAXINFO:
        ((MINMAXINFO*)lp)->ptMinTrackSize = {px(640), px(480)};
        return 0;
    case WM_SYSCOLORCHANGE:  // high contrast turned on or off
        apply_theme();
        return 0;
    case WM_SETTINGCHANGE:  // the user switched the Windows app theme
        if (lp && wcscmp((const wchar_t*)lp, L"ImmersiveColorSet") == 0 && theme_id_ == "system") apply_theme();
        return 0;
    case WM_CLOSE:
        set_visible(false);
        if (on_closed) on_closed();
        return 0;
    }
    return DefWindowProcW(wnd_, msg, wp, lp);
}

}  // namespace rty::app
