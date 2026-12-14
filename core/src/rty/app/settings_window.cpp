/// @file
/// Implementation of rty/app/settings_window.h.
/// @ingroup app
#include "rty/app/settings_window.h"
#include "rty/app/warnings.h"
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
static SettingsWindow* s_instance = nullptr;        ///< the one window, for its pages' background
static const wchar_t ARROW[] = L" \u203a ";         ///< between a page's title and its sub-page's: "Plugins › VRChat"

/// The Windows "Choose your app mode" setting: dark when AppsUseLightTheme is 0.
/// @return True if apps should be dark.
static bool system_prefers_dark() {
    DWORD light = 1, size = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light == 0;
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
    on_warnings([] {  // Home's bar follows the app's warnings (a listener for the app's life: not `this`)
        if (s_instance && s_instance->home_) s_instance->home_->refresh();
    });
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
    SetWindowLongPtrW(nav_, GWL_STYLE, GetWindowLongPtrW(nav_, GWL_STYLE) | WS_CLIPSIBLINGS);  // Find's list covers it
    find_ = std::make_unique<FindBox>(inst, wnd_, fonts_, palette_);
    find_->items = [this] {
        std::vector<find::Item> out;
        for (size_t i = 0; i < nav_entries_.size(); ++i) {
            const auto& e = nav_entries_[i];
            out.push_back({e.title, L"", L"", L"", {}, false, (int)i, -1});
            if (Page* page = Page::of(e.page))
                for (auto& r : page->entries()) {
                    if (r.label == L"Font") r.choices.clear();  // greta: product names, they'd flood every short word
                    out.push_back({e.title, r.group, r.label, r.description, r.choices, r.advanced, (int)i, r.row});
                }
        }
        return out;
    };
    find_->on_open = [this](const find::Item& item) {
        if (item.page_index >= (int)nav_entries_.size()) return;
        HWND page = nav_entries_[(size_t)item.page_index].page;
        SendMessageW(nav_, LB_SETCURSEL, item.page_index, 0);
        show_page(item.page_index);
        Page* view = Page::of(page);
        if (view && item.row >= 0) view->reveal(item.row);
        LOG_INFO(log_, "find: opened %s, row %d", narrow(nav_entries_[(size_t)item.page_index].name).c_str(), item.row);
    };
    // Pages are the window's children, beside the navigation, so their notifications reach wnd_proc.
    auto page = [&] {
        return CreateWindowExW(WS_EX_CONTROLPARENT, L"rty-settings-page", L"", WS_CHILD, 0, 0, 0, 0, wnd_, nullptr,
                               inst, nullptr);
    };
    apply_theme();
    subtitles_page_ = std::make_unique<SubtitlesPage>(
        inst, *this, fonts_, palette_, style_, [this] { on_style_changed_(); },
        [this](const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
               std::function<std::string(bool)> done) { open_picker(title, initial, live, done); },
        log_);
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

void SettingsWindow::sync_settings() {
    if (subtitles_page_) subtitles_page_->sync();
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
    // Shortcuts lists every plugin's shortcuts too, whichever page comes first (greta, N6).
    PluginPage* shortcuts = nullptr;
    for (auto& p : plugin_pages_)
        if (p->plugin() == "shortcuts") shortcuts = p.get();
    if (shortcuts && plugin == "shortcuts") {
        for (auto& p : plugin_pages_)
            if (p.get() != shortcuts) shortcuts->link_hotkeys(*p);
    } else if (shortcuts) {
        shortcuts->link_hotkeys(*plugin_pages_.back());
    }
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

void SettingsWindow::set_outputs(outputs::Router* router, std::map<std::string, OutputLabel> labels) {
    outputs_ = router;
    outputs_page_.reset();
    if (router) {
        for (auto& p : plugin_pages_) labels[p->plugin()].page = true;  // a › to it
        outputs_page_ = std::make_unique<OutputsPage>(
            inst_, wnd_, fonts_, palette_, *router, std::move(labels),
            [this](const std::string& name) {
                if (name == "on-screen") return (void)select_page("subtitles");
                for (size_t i = 0; i < nav_entries_.size(); ++i)
                    for (auto& p : plugin_pages_)
                        if (p->plugin() == name && nav_entries_[i].page == p->hwnd()) {
                            SendMessageW(nav_, LB_SETCURSEL, i, 0);
                            show_page((int)i);
                        }
            },
            log_);
        outputs_page_->on_switched = [this] { refresh_outputs(); };
    }
    rebuild_nav();
    layout();
}

void SettingsWindow::refresh_outputs() {
    if (home_) home_->refresh();  // its setup follows the outputs (greta, S-g)
    if (outputs_page_) outputs_page_->refresh();
    if (plugins_) plugins_->refresh(outputs_ ? outputs_->rows() : std::vector<outputs::Router::Row>{});
}

std::string SettingsWindow::output_command(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string name = arg.substr(0, sp), state = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (!outputs_ || (state != "on" && state != "off")) return "err usage: output <name> on|off";
    if (!outputs_page_->set(name, state == "on")) return "err no output named " + name;  // as the user's click
    const auto* row = outputs_->find(name);
    return std::string(row->running == (state == "on") ? "ok " : "err ") + name + " " + row->status;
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
    setup.report = [this] {
        if (on_report) on_report();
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

std::string SettingsWindow::find(const std::string& arg) {
    if (arg.rfind("open ", 0) == 0) {
        if (!find_->open(std::atoi(arg.c_str() + 5) - 1)) return "err no hit " + arg.substr(5);
        int sel = (int)SendMessageW(nav_, LB_GETCURSEL, 0, 0);
        Page* view = sel >= 0 && sel < (int)nav_entries_.size() ? Page::of(nav_entries_[(size_t)sel].page) : nullptr;
        return "ok " + page() + " row=" + std::to_string(view ? view->flashing() : -1);
    }
    if (arg == "focus") return std::string("ok focus=") + (GetFocus() == find_->edit() ? "box" : "elsewhere");
    if (arg == "clear")
        find_->set_text(L"");
    else if (!arg.empty())
        find_->set_text(widen(arg));
    std::string out = "ok " + std::to_string(find_->hits().size());
    for (auto& h : find_->hits())  // as the list shows them
        out += " " + narrow(h.name) + (h.place.empty() ? "" : " (" + narrow(h.place) + ")") + " |";
    return out + " " + narrow(find_->footer());
}

std::string SettingsWindow::scroll(const std::string& arg) {
    int sel = (int)SendMessageW(nav_, LB_GETCURSEL, 0, 0);
    Page* page = sel >= 0 && sel < (int)nav_entries_.size() ? Page::of(nav_entries_[sel].page) : nullptr;
    if (!page) return "err the page shown isn't built on the page kit";
    if (arg.empty()) return "err usage: scroll <row|top|bottom>";
    return page->scroll_to(arg) ? "ok scrolled=" + arg : "err no row " + arg + " on this page";
}

std::string SettingsWindow::dropdown(const std::string& label) {
    int sel = (int)SendMessageW(nav_, LB_GETCURSEL, 0, 0);
    Page* page = sel >= 0 && sel < (int)nav_entries_.size() ? Page::of(nav_entries_[sel].page) : nullptr;
    if (!page) return "err the page shown isn't built on the page kit";
    std::string state = page->dropdown_state(label);
    return state.empty() ? "err no drop-down on row " + label : "ok " + state;
}

std::string SettingsWindow::home_setup() const {
    return home_ ? "ok " + narrow(home_->setup_shown()) : "err no Home page";
}

std::string SettingsWindow::page_rows(const std::string& plugin) {
    if ((plugin == "home" && home_) || (plugin == "speech model" && model_view_) || plugin == "subtitles" ||
        (plugin == "outputs" && outputs_page_)) {
        std::string out = "ok";
        for (auto& row : plugin == "home"           ? home_->describe()
                         : plugin == "speech model" ? model_view_->describe()
                         : plugin == "outputs"      ? outputs_page_->describe()
                                                    : subtitles_page_->describe())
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
    if (plugin == "subtitles") {
        if (on == "bottom")
            subtitles_page_->scroll_to_bottom();
        else if (!on.empty())
            subtitles_page_->set_advanced(on == "on");
        return std::string("ok advanced=") + (subtitles_page_->advanced() ? "on" : "off");
    }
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

std::string SettingsWindow::picker_command(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string verb = arg.substr(0, sp), rest = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (verb == "open") {
        if (subtitles_page_->pick(rest)) return "ok picker=" + rest;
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
    if (find_) find_->set_palette(palette_);
    if (outputs_page_) outputs_page_->set_palette(palette_);
    if (subtitles_page_) subtitles_page_->set_palette(palette_);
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

void SettingsWindow::layout() {
    RECT rc;
    GetClientRect(wnd_, &rc);
    find_->place(px(8), px(8), nav_width(), rc.bottom - px(8));
    int nav_top = px(8) + FindBox::height() + px(8);
    MoveWindow(nav_, px(8), nav_top, nav_width(), rc.bottom - nav_top - px(8), TRUE);
    int x = px(8) + nav_width() + px(16), y = px(72), w = rc.right - x - px(8), h = rc.bottom - y;
    for (auto& e : nav_entries_) SetWindowPos(e.page, HWND_TOP, x, y, w, h, SWP_NOACTIVATE);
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
        // A setup covers speech detection too: Home shows the setup the settings match at all times (greta, S-g).
        if (PluginPage* listening = find("listening"))
            listening->on_update = [this](const std::string&) {
                if (home_) home_->refresh();
            };
    }
    PluginPage* engine = model_engine_.empty() ? nullptr : find(model_engine_);
    auto add = [&](const std::wstring& name, wchar_t icon, HWND page, const wchar_t* under = nullptr) {
        if (page) nav_entries_.push_back({name, under ? under + std::wstring(ARROW) + name : name, icon, page});
    };
    // Issue #54's order. Until its pages are built (#79), today's pages stand under the new names.
    add(L"Home", 0xE80F, home_ ? home_->hwnd() : nullptr);
    add(L"Speech detection", 0, plugin_page("listening"), L"Home");
    add(L"Subtitles", 0xE8F2, subtitles_page_->hwnd());
    if (outputs_page_) add(L"Where subtitles go", 0xE72A, outputs_page_->hwnd());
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
    ShowWindow(subtitles_page_->hwnd(), SW_HIDE);
    if (outputs_page_) ShowWindow(outputs_page_->hwnd(), SW_HIDE);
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
        if (home_ && nav_entries_[index].page == home_->hwnd()) home_->refresh();     // a setup changed meanwhile
        if (about_ && nav_entries_[index].page == about_->hwnd()) about_->refresh();  // the Start/stop key
        ShowWindow(nav_entries_[index].page, SW_SHOW);
    }
    layout();  // a page just added hasn't been placed yet; this also repaints the title
}

void SettingsWindow::set_visible(bool visible) {
    ShowWindow(wnd_, visible ? SW_SHOW : SW_HIDE);
    if (on_visible) on_visible(visible);
    if (!visible) return;
    if (home_) home_->refresh();  // settings changed while it was hidden (tray, shortcuts, IPC)
    SetForegroundWindow(wnd_);    // allowed: we're handling our own hotkey, the tray or IPC
    SetFocus(nav_);               // the keyboard starts in the navigation
    // Focus cues (the nav's ring) start hidden, as in Windows' own windows; a key press shows them (translate()).
    SendMessageW(wnd_, WM_CHANGEUISTATE, MAKEWPARAM(UIS_SET, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);
    InvalidateRect(nav_, nullptr, FALSE);
}

bool SettingsWindow::visible() const { return IsWindowVisible(wnd_); }

bool SettingsWindow::focus_cues() const { return !(SendMessageW(wnd_, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS); }

void SettingsWindow::press(UINT vk, bool ctrl) {
    HWND focus = GetFocus();
    MSG msg{focus && (focus == wnd_ || IsChild(wnd_, focus)) ? focus : nav_, WM_KEYDOWN, vk, 1};
    pressing_ctrl_ = ctrl;
    if (!translate(msg)) DispatchMessageW(&msg);  // as the message loop does, but now: IPC replies come first
    pressing_ctrl_ = false;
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
    const bool ctrl = pressing_ctrl_ || GetKeyState(VK_CONTROL) < 0;
    if (find_->key(msg, ctrl)) return true;
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_TAB && ctrl) {
        step_page(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
        return true;
    }
    return IsDialogMessageW(wnd_, &msg);  // Tab and Shift+Tab between controls, arrows in the navigation
}

bool SettingsWindow::control_text(const std::string& key, std::string& out) const {
    return subtitles_page_->get(key, out);
}

bool SettingsWindow::set_control_text(const std::string& key, const std::string& text) {
    return subtitles_page_->set(key, text);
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
        return TRUE;
    }
    case WM_SIZE:
        if (nav_) layout();
        return 0;
    case WM_NOTIFY:
        return 0;
    case WM_COMMAND:
        if ((HWND)lp == nav_ && HIWORD(wp) == LBN_SELCHANGE) {
            show_page((int)SendMessageW(nav_, LB_GETCURSEL, 0, 0));
            return 0;
        }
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
