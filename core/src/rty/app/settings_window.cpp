/// @file
/// Implementation of rty/app/settings_window.h.
/// @ingroup app
#include "rty/app/settings_window.h"
#include "rty/app/warnings.h"
#include "rty/app/app_icon.h"
#include "rty/app/debug_window.h"
#include "rty/app/page_ids.h"
#include "rty/core/lang.h"
#include "rty/core/utf8.h"
#include <commctrl.h>
#include <uxtheme.h>
#include <cstdio>
#include <cstdlib>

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

/// ASCII lower case, for IDs.
/// @param s The ID, or a plugin page's title to make one of.
/// @return It in lower case.
static std::string lower(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);  // not shown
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
    s_instance = this;

    wnd_ = CreateWindowExW(0, L"rty-settings", L"R-TP0", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT,
                           CW_USEDEFAULT, px(1000), px(720), nullptr, nullptr, inst, this);
    set_app_icon(wnd_);
    nav_ = make_nav(wnd_, inst, fonts_);
    SetWindowLongPtrW(nav_, GWL_STYLE, GetWindowLongPtrW(nav_, GWL_STYLE) | WS_CLIPSIBLINGS);  // Find's list covers it
    find_ = std::make_unique<FindBox>(inst, wnd_, fonts_, palette_);
    // Owner-drawn (draw_link): the theme's accent for links, the Fluent Back glyph; each a tab stop with its name.
    auto link = [&](const wchar_t* text) {
        return CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 0, wnd_, nullptr,
                               inst, nullptr);
    };
    back_ = link(L"Back");
    up_ = link(L"");
    all_plugins_ = link(L"See all plugins");
    SetWindowSubclass(up_, up_proc, 0, (DWORD_PTR)this);
    for (HWND b : {back_, up_, all_plugins_}) SetWindowSubclass(b, link_proc, 1, 0);
    ShowWindow(back_, SW_SHOW);
    EnableWindow(back_, FALSE);
    find_->items = [this] {
        std::vector<find::Item> out;
        // A row that stands for a plugin goes by its page's ID, but not an engine's: Speech model is more than that.
        std::map<std::string, std::string> plugin_ids;
        for (auto& e : nav_entries_)
            if (!e.plugin.empty() && e.id != page_id::SPEECH_MODEL) plugin_ids[e.plugin] = e.id;
        for (size_t i = 0; i < nav_entries_.size(); ++i) {
            const auto& e = nav_entries_[i];
            const std::vector<std::string> path = path_ids((int)i);
            out.push_back({e.title, L"", L"", L"", {}, false, (int)i, -1, path, e.id});
            if (Page* page = Page::of(e.page))
                for (auto& r : page->entries()) {
                    if (r.id == "font") r.choices.clear();  // greta: product names, they'd flood every short word
                    auto plugin = plugin_ids.find(r.id);
                    out.push_back({e.title, r.group, r.label, r.description, r.choices, r.advanced, (int)i, r.row, path,
                                   plugin == plugin_ids.end() ? r.id : plugin->second});
                }
        }
        return out;
    };
    find_->on_open = [this](const find::Item& item) {
        if (item.page_index >= (int)nav_entries_.size()) return;
        HWND page = nav_entries_[(size_t)item.page_index].page;
        show_page(item.page_index, true);
        Page* view = Page::of(page);
        if (view && item.row >= 0) view->reveal(item.row);
        LOG_INFO(log_, "find: opened %s, row %d", nav_entries_[(size_t)item.page_index].id.c_str(), item.row);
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
    std::function<void(Page&, const std::string&, Page::RowId)> after_field;
    if (!models.empty() && !models_) {  // the first engine's page is Speech model
        models_ = std::make_unique<ModelCards>(models, model_source, [this] { return input_page(plugin_pages_); });
        model_engine_ = plugin;
        extra = [this](Page& view, bool advanced) { models_->add(view, advanced); };
    } else if (plugin == "listening") {  // Listening leads to the speech model, the step after finding speech
        extra = [this](Page& view, bool advanced) {
            if (advanced) return;  // at the top only; it's called again for the advanced part
            view.group(L"");
            view.add_link(view.row(L"Speech model",
                                   L"The model that turns speech into text, and the graphics card "
                                   L"it uses"),
                          [this] { select_page(page_id::SPEECH_MODEL); });
        };
        // The voice model's one setting sits under Find speech by, shown while it's picked (UI audit 💡2): the
        // slider changes the plugin's own field, which its page under Plugins shows too.
        after_field = [this](Page& view, const std::string& key, Page::RowId row) {
            PluginPage* voice = nullptr;
            for (auto& p : plugin_pages_)
                if (p->plugin() == "silero") voice = p.get();                     // not shown
            const plugins::Field* sure = voice ? voice->field("sure") : nullptr;  // not shown
            if (key != "find" || !sure) return;                                   // not shown
            std::string value;
            voice->get(sure->key, value);
            certainty_row_ = view.row(widen(sure->label), widen(sure->description), row);
            view.set_id(certainty_row_, voice->plugin() + "." + sure->key);
            certainty_ = view.add_slider(
                certainty_row_, sure->min, sure->max, std::atoi(value.c_str()),
                [unit = widen(sure->unit)](int v) { return std::to_wstring(v) + unit; },
                [voice, key = sure->key](int v) {
                    std::string why;
                    voice->set(key, std::to_string(v), why);
                });
            voice->on_update = [this, voice, &view, key = sure->key](const std::string&) {
                std::string v;
                if (voice->get(key, v)) view.set_value(certainty_, std::atoi(v.c_str()));
            };
        };
    }
    plugin_pages_.push_back(std::make_unique<PluginPage>(
        inst_, wnd_, fonts_, palette_, plugin, page,
        [this](const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
               std::function<std::string(bool)> done) { open_picker(title, initial, live, done); },
        log_, extra, extra && models_ && model_engine_ == plugin && models_->has_more(), plugin == model_engine_,
        after_field));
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
                if (name == "on-screen") return (void)select_page(page_id::SUBTITLES);
                for (size_t i = 0; i < nav_entries_.size(); ++i)
                    for (auto& p : plugin_pages_)
                        if (p->plugin() == name && nav_entries_[i].page == p->hwnd()) show_page((int)i, true);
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
    loader_ = setup.loader;  // the plugin pages go under Subtitles or Listening by kind (rebuild_nav)
    setup.page_of = [this](const std::string& plugin) {
        for (auto& p : plugin_pages_)
            if (p->plugin() == plugin) return lower(p->title());
        return std::string();
    };
    setup.title_of = [this](const std::string& plugin) {
        for (auto& p : plugin_pages_)
            if (p->plugin() == plugin) return widen(p->title());
        return std::wstring();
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
        int sel = current_;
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
    int sel = current_;
    Page* page = sel >= 0 && sel < (int)nav_entries_.size() ? Page::of(nav_entries_[sel].page) : nullptr;
    if (!page) return "err the page shown isn't built on the page kit";
    if (arg.empty()) return "err usage: scroll <row|top|bottom>";
    return page->scroll_to(arg) ? "ok scrolled=" + arg : "err no row " + arg + " on this page";
}

std::string SettingsWindow::dropdown(const std::string& label) {
    // The page shown: the navigation's selection is only its top entry (nav v4).
    Page* page = current_ >= 0 ? Page::of(nav_entries_[(size_t)current_].page) : nullptr;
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
        std::string rest = sp2 == std::string::npos ? "" : arg.substr(sp2 + 1), box;
        bool typed = rest.rfind("--type ", 0) == 0;  // typed into its box, which is then left (#205)
        if (typed && !p->type(key, rest.substr(7), box)) return "err " + key + " has no box to type in";  // not shown
        if (!typed && sp2 != std::string::npos && !p->set(key, rest, why)) return "err " + key + " " + why;
        p->get(key, value);
        if (typed) return "ok " + key + "=" + value + " box=" + box;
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
    MoveWindow(nav_, px(8), nav_top, nav_width(), rc.bottom - nav_top - px(8), FALSE);
    int x = px(8) + nav_width() + px(16), y = px(72) + (from_.empty() ? 0 : px(24)), w = rc.right - x - px(8);
    // The tab order is the z-order: Back, Find, the navigation, the path's links, the page (nav v4).
    // Back always where it is, greyed when there's nothing to go back to, so the title never moves (ada).
    SetWindowPos(back_, HWND_TOP, x, px(18), px(40), px(40), SWP_NOACTIVATE | SWP_NOREDRAW);
    HWND after = back_;
    for (HWND w : {GetParent(find_->edit()), nav_, up_, all_plugins_}) {
        SetWindowPos(w, after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOREDRAW);
        after = w;
    }
    // Only the page shown: laying out every hidden one too made a switch to or from a sub-page slow.
    if (current_ >= 0 && current_ < (int)nav_entries_.size())
        SetWindowPos(nav_entries_[(size_t)current_].page, after, x, y, w, rc.bottom - y, SWP_NOACTIVATE | SWP_NOREDRAW);
    int left = title_left(), link = 0;
    HDC dc = GetDC(wnd_);
    auto width = [&](HWND b, HFONT font) {
        wchar_t text[256] = L"";
        GetWindowTextW(b, text, 256);
        HGDIOBJ old = SelectObject(dc, font);
        SIZE sz{};
        GetTextExtentPoint32W(dc, text, (int)wcslen(text), &sz);
        SelectObject(dc, old);
        return (int)sz.cx + px(8);  // room for the focus ring
    };
    if (IsWindowVisible(up_)) {
        link = width(up_, fonts_.title);
        MoveWindow(up_, left - px(4), px(14), link, px(48), FALSE);
    }
    if (IsWindowVisible(all_plugins_)) {
        HGDIOBJ old = SelectObject(dc, fonts_.text);
        SIZE sz{};
        GetTextExtentPoint32W(dc, from_.c_str(), (int)from_.size(), &sz);
        SelectObject(dc, old);
        MoveWindow(all_plugins_, left + sz.cx - px(4), px(64), width(all_plugins_, fonts_.text), px(24), FALSE);
    }
    ReleaseDC(wnd_, dc);
    if (current_ >= 0 &&
        current_ < (int)nav_entries_.size())  // only now: a page laid out in sight draws its scroll bar
        SetWindowPos(nav_entries_[(size_t)current_].page, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW | SWP_SHOWWINDOW);
    commit_all();
}

int SettingsWindow::title_left() const { return px(8) + nav_width() + px(16) + px(48); }

void SettingsWindow::rebuild_nav() {
    HWND shown = current_ >= 0 && current_ < (int)nav_entries_.size() ? nav_entries_[current_].page : nullptr;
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
        home_->to_download = model_source.to_download;
        home_->refresh();
        auto home = input->on_update;  // Home's; Speech model follows the same changes
        input->on_update = [this, home](const std::string& key) {
            if (home) home(key);
            if (models_) models_->refresh();
        };
        if (models_) models_->refresh();
    }
    if (PluginPage* listening = find("listening")) {
        // While the voice model finds the speech, the rows only Loudness uses grey out and its own group hides.
        auto loudness_rows = [this, listening] {
            std::string by;
            const bool loud = !listening->get("find", by) || by != "voice";  // not shown
            const std::string why = narrow(lang::text("listening.only_loudness"));
            for (const char* key : {"min_level_db", "band_filter"}) listening->set_active(key, loud, why);  // not shown
            for (auto& f : listening->page().fields)
                if (f.group == "Loudness (CFAR)") listening->show_field(f.key, loud);  // not shown
            if (certainty_row_ >= 0) listening->view().show_row(certainty_row_, !loud);
        };
        loudness_rows();
        // A setup covers speech detection too: Home shows the setup the settings match at all times (greta, S-g).
        listening->on_update = [this, loudness_rows](const std::string& key) {
            if (key == "find") loudness_rows();  // not shown
            if (home_) home_->refresh();
        };
    }
    PluginPage* engine = model_engine_.empty() ? nullptr : find(model_engine_);
    // A page with no parent is a navigation entry (icon); one under another is reached from it.
    auto add = [&](const std::string& id, const std::wstring& name, wchar_t icon, HWND page, int parent = -1,
                   const std::string& plugin = "") {
        if (!page) return -1;
        std::wstring title = parent >= 0 ? nav_entries_[(size_t)parent].title + ARROW + name : name;
        nav_entries_.push_back({id, name, title, parent >= 0 ? (wchar_t)0 : icon, page, parent, plugin});
        return (int)nav_entries_.size() - 1;
    };
    // Plugin pages by the plugin's job: outputs under Subtitles, the rest (detectors, noise filters, more engines)
    // under Listening. Before set_plugins() the kind isn't known yet: Subtitles for now.
    auto output = [this](const std::string& plugin) {
        const plugins::Plugin* pl = loader_ ? loader_->find(plugin) : nullptr;
        return !pl || !pl->info || pl->info->kind == plugins::Kind::Output;
    };
    auto plugin_pages = [&](bool outputs, int parent) {
        for (auto& p : plugin_pages_) {
            const std::string& n = p->plugin();
            if (n != "input" && n != "listening" && n != model_engine_ && n != "shortcuts" && output(n) == outputs)
                add(lower(p->title()), widen(p->title()), 0, p->hwnd(), parent, n);
        }
    };
    // nav v4's six entries (design/nav, approved in question 7).
    add(page_id::HOME, L"Home", 0xE80F, home_ ? home_->hwnd() : nullptr);
    int subtitles = add(page_id::SUBTITLES, L"Subtitles", 0xE8F2, subtitles_page_->hwnd());
    if (outputs_page_) add(page_id::OUTPUTS, L"Where subtitles go", 0, outputs_page_->hwnd(), subtitles);
    plugin_pages(true, subtitles);
    // shortcut: today's speech detection page stands as Listening until its steps view (B4).
    int listening = add(page_id::LISTENING, L"Listening", 0xE720, plugin_page("listening"));
    // shortcut: one engine's page is Speech model; a second engine needs the Engine choice back on it.
    add(page_id::SPEECH_MODEL, L"Speech model", 0,
        engine        ? engine->hwnd()
        : model_view_ ? model_view_->hwnd()
                      : nullptr,
        listening, model_engine_);
    plugin_pages(false, listening);
    add(page_id::SHORTCUTS, L"Shortcuts", 0xE765, plugin_page("shortcuts"));
    add(page_id::PLUGINS, L"Plugins", 0xEA86, plugins_ ? plugins_->hwnd() : nullptr);
    add(page_id::ABOUT, L"About and help", 0xE946, about_ ? about_->hwnd() : nullptr);

    SendMessageW(nav_, WM_SETREDRAW, FALSE, 0);
    SendMessageW(nav_, LB_RESETCONTENT, 0, 0);
    nav_rows_.clear();
    int keep = 0;
    for (size_t i = 0; i < nav_entries_.size(); ++i) {
        if (nav_entries_[i].page == shown) keep = (int)i;
        if (nav_entries_[i].parent >= 0) continue;
        SendMessageW(nav_, LB_ADDSTRING, 0, (LPARAM)nav_entries_[i].name.c_str());
        nav_rows_.push_back((int)i);
    }
    SendMessageW(nav_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(nav_, nullptr, TRUE);
    current_ = -1;  // the entries were made again: what Back remembers is by ID
    show_page(keep);
}

void SettingsWindow::show_page(int index, bool remember) {
    bool known = index >= 0 && index < (int)nav_entries_.size();
    if (known && index == current_ && IsWindowVisible(nav_entries_[(size_t)index].page)) return;  // nothing to repaint
    if (remember && known && current_ >= 0 && current_ != index) history_.push_back(nav_entries_[(size_t)current_].id);
    // Nothing here paints by itself: layout() shows the page and commits it with the menu and the header.
    auto show = [this](HWND w, bool on) {
        if (!on && (GetFocus() == w || IsChild(w, GetFocus()))) SetFocus(wnd_);  // as ShowWindow does
        SetWindowPos(w, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW |
                         (on ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
    };
    auto silently = [](HWND w, const std::function<void()>& change) {
        SendMessageW(w, WM_SETREDRAW, FALSE, 0);
        change();
        SendMessageW(w, WM_SETREDRAW, TRUE, 0);
    };
    show(subtitles_page_->hwnd(), false);
    if (outputs_page_) show(outputs_page_->hwnd(), false);
    if (about_) show(about_->hwnd(), false);
    if (plugins_) {
        show(plugins_->hwnd(), false);
        // Never stale when shown: the outputs may have been switched from the tray, a shortcut or IPC.
        if (index >= 0 && index < (int)nav_entries_.size() && nav_entries_[index].page == plugins_->hwnd() && outputs_)
            plugins_->refresh(outputs_->rows());
    }
    for (auto& p : plugin_pages_) show(p->hwnd(), false);
    if (home_) show(home_->hwnd(), false);
    if (model_view_) show(model_view_->hwnd(), false);
    from_.clear();
    from_plugin_.clear();
    show(up_, false);
    up_hot_ = false;
    show(all_plugins_, false);
    if (known) {
        current_ = index;
        const NavEntry& e = nav_entries_[(size_t)index];
        if (home_ && e.page == home_->hwnd()) home_->refresh();     // a setup changed meanwhile
        if (about_ && e.page == about_->hwnd()) about_->refresh();  // the Start/stop key
        int top = index;                                            // the navigation marks the entry the page is under
        while (nav_entries_[(size_t)top].parent >= 0) top = nav_entries_[(size_t)top].parent;
        for (size_t row = 0; row < nav_rows_.size(); ++row)
            if (nav_rows_[row] == top)
                silently(nav_, [&] { SendMessageW(nav_, LB_SETCURSEL, row, 0); });  // doesn't notify
        if (e.parent >= 0) {                                                        // the path's parent is a link
            SetWindowTextW(up_, nav_entries_[(size_t)e.parent].title.c_str());
            show(up_, true);
        }
        const plugins::Plugin* pl = loader_ && !e.plugin.empty() ? loader_->find(e.plugin) : nullptr;
        if (pl && pl->info) {
            std::string name = *pl->info->display_name ? pl->info->display_name : pl->name;
            from_plugin_ = name + " " + pl->info->version;
            from_ = L"From the plugin " + widen(from_plugin_) + L" \u00b7 ";
            show(all_plugins_, true);
        }
    }
    if (history_.empty() && GetFocus() == back_) SetFocus(nav_);  // disabled, it would keep the keyboard
    silently(back_, [&] { EnableWindow(back_, !history_.empty()); });
    layout();
}

void SettingsWindow::draw_link(const DRAWITEMSTRUCT& d) {
    wchar_t text[256] = L"";
    GetWindowTextW(d.hwndItem, text, 256);
    RECT r = d.rcItem;
    FillRect(d.hDC, &r, bg_brush_);
    SetBkMode(d.hDC, TRANSPARENT);
    bool back = d.hwndItem == back_;
    // The path's parent is part of the title: muted, and a link's look only under the mouse (design/nav).
    const bool up = d.hwndItem == up_, hc = palette_.high_contrast;
    COLORREF color = palette_.accent;
    if (back) color = (d.itemState & ODS_DISABLED) ? palette_.muted : palette_.text;
    if (up) color = hc ? GetSysColor(COLOR_HOTLIGHT) : up_hot_ ? palette_.text : palette_.muted;
    SetTextColor(d.hDC, color);
    HGDIOBJ old = SelectObject(d.hDC, back ? fonts_.icons : up ? fonts_.title : fonts_.text);
    const wchar_t* shown = back ? L"\uE72B" : text;  // Back's glyph; its name stays "Back" for screen readers
    RECT t = r;
    if (!back) t.left += px(4);  // the focus ring's room: the text lines up with what's beside it
    if (d.itemState & ODS_SELECTED) OffsetRect(&t, 0, 1);
    DrawTextW(d.hDC, shown, -1, &t,
              (back ? DT_CENTER : DT_LEFT) | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    if (up ? up_hot_ || hc : !back) {  // a link reads as one without color too (high contrast, color blindness)
        SIZE sz{};
        GetTextExtentPoint32W(d.hDC, text, (int)wcslen(text), &sz);
        TEXTMETRICW tm{};
        GetTextMetricsW(d.hDC, &tm);
        int base = (r.top + r.bottom + tm.tmHeight) / 2 - tm.tmDescent + px(2);
        RECT line{t.left, base, std::min<LONG>(t.left + sz.cx, r.right), base + std::max(1, px(1))};
        HBRUSH b = CreateSolidBrush(color);
        FillRect(d.hDC, &line, b);
        DeleteObject(b);
    }
    SelectObject(d.hDC, old);
    if ((d.itemState & ODS_FOCUS) && focus_cues()) {  // the ring after keyboard use, as the navigation's
        HPEN pen = CreatePen(PS_SOLID, px(2), palette_.focus);
        HGDIOBJ op = SelectObject(d.hDC, pen), ob = SelectObject(d.hDC, GetStockObject(NULL_BRUSH));
        RoundRect(d.hDC, r.left + 1, r.top + 1, r.right - 1, r.bottom - 1, px(4), px(4));
        SelectObject(d.hDC, op);
        SelectObject(d.hDC, ob);
        DeleteObject(pen);
    }
}

void SettingsWindow::paint_title(HDC dc) {
    RECT all;
    GetClientRect(wnd_, &all);
    FillRect(dc, &all, bg_brush_);
    int sel = current_;
    if (sel >= 0 && sel < (int)nav_entries_.size()) {
        const NavEntry& e = nav_entries_[(size_t)sel];
        RECT rc;
        GetClientRect(wnd_, &rc);
        RECT title = {title_left(), px(12), rc.right - px(8), px(64)};
        if (e.parent >= 0) {  // the parent's link is up_; the rest after it
            RECT link;
            GetWindowRect(up_, &link);
            MapWindowPoints(nullptr, wnd_, (POINT*)&link, 2);
            title.left = link.right - px(4);
        }
        SetBkMode(dc, TRANSPARENT);
        HGDIOBJ old = SelectObject(dc, fonts_.title);
        if (e.parent >= 0) {
            SIZE arrow{};
            GetTextExtentPoint32W(dc, ARROW, (int)wcslen(ARROW), &arrow);
            SetTextColor(dc, palette_.muted);
            DrawTextW(dc, ARROW, -1, &title, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
            title.left += arrow.cx;
        }
        SetTextColor(dc, palette_.text);
        DrawTextW(dc, (e.parent >= 0 ? e.name : e.title).c_str(), -1, &title,
                  DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        if (!from_.empty()) {  // "From the plugin Echo 1.0 · " before the See all plugins link
            RECT from = {title_left(), px(64), rc.right - px(8), px(88)};
            SelectObject(dc, fonts_.text);
            SetTextColor(dc, palette_.muted);
            DrawTextW(dc, from_.c_str(), -1, &from, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        }
        SelectObject(dc, old);
    }
}

LRESULT CALLBACK SettingsWindow::link_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, link_proc, id);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) return commit_control(hwnd), 0;
    return DefSubclassProc(hwnd, msg, wp, lp);
}

void SettingsWindow::commit_all() {
    if (!IsWindowVisible(wnd_) || IsIconic(wnd_)) return;  // Windows has it painted when it shows
    committing_ = true;
    commit_window(wnd_, [this](HDC mem) { paint_title(mem); }, {GetParent(find_->edit()), find_->panel()});
    committing_ = false;
}

LRESULT CALLBACK SettingsWindow::up_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    auto* self = (SettingsWindow*)ref;
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, up_proc, id);
    // An owner-drawn button doesn't say when the mouse is over it. Hidden by its own click, it gets no WM_MOUSELEAVE.
    if ((msg == WM_MOUSEMOVE && !self->up_hot_) || msg == WM_MOUSELEAVE || (msg == WM_SHOWWINDOW && !wp)) {
        self->up_hot_ = msg == WM_MOUSEMOVE;
        TRACKMOUSEEVENT track{sizeof track, TME_LEAVE, hwnd, 0};
        if (self->up_hot_) TrackMouseEvent(&track);
        InvalidateRect(hwnd, nullptr, FALSE);
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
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

bool SettingsWindow::focus_cues() const { return rty::app::focus_cues(wnd_); }

void SettingsWindow::press(UINT vk, bool ctrl) {
    HWND focus = GetFocus(), picker = picker_hwnd();
    bool ours =
        focus && (focus == wnd_ || IsChild(wnd_, focus) || (picker && (focus == picker || IsChild(picker, focus))));
    MSG msg{ours ? focus : nav_, WM_KEYDOWN, vk, 1};
    pressing_ctrl_ = ctrl;
    if (!translate(msg)) DispatchMessageW(&msg);  // as the message loop does, but now: IPC replies come first
    pressing_ctrl_ = false;
}

std::vector<std::string> SettingsWindow::path_ids(int index) const {
    std::vector<std::string> out;
    for (; index >= 0; index = nav_entries_[(size_t)index].parent)
        out.insert(out.begin(), nav_entries_[(size_t)index].id);
    return out;
}

int SettingsWindow::page_index(const std::string& name) const {
    std::string want = lower(name);
    if (want == page_id::LISTENING_OLD) want = page_id::LISTENING;  // tests, IPC
    for (size_t i = 0; i < nav_entries_.size(); ++i) {
        std::string path;
        for (auto& id : path_ids((int)i)) path += (path.empty() ? "" : narrow(ARROW)) + id;
        if (nav_entries_[i].id == want || path == want) return (int)i;
    }
    return -1;
}

bool SettingsWindow::select_page(const std::string& name, bool remember) {
    int i = page_index(name);
    if (i >= 0) show_page(i, remember);
    return i >= 0;
}

bool SettingsWindow::back() {
    while (!history_.empty()) {  // a page that's gone (its plugin unloaded) is skipped
        int i = page_index(history_.back());
        history_.pop_back();
        if (i >= 0 && i != current_) {
            show_page(i);
            return true;
        }
    }
    if (GetFocus() == back_) SetFocus(nav_);
    EnableWindow(back_, FALSE);
    return false;
}

bool SettingsWindow::up() {
    if (current_ < 0 || current_ >= (int)nav_entries_.size() || nav_entries_[(size_t)current_].parent < 0) return false;
    show_page(nav_entries_[(size_t)current_].parent, true);
    return true;
}

std::string SettingsWindow::page() const {
    return current_ >= 0 && current_ < (int)nav_entries_.size() ? nav_entries_[(size_t)current_].id : "";
}

std::string SettingsWindow::page_heading() const {
    if (current_ < 0 || current_ >= (int)nav_entries_.size()) return "path=- | back=off | from=-";
    return "path=" + narrow(nav_entries_[current_].title) + " | back=" + (history_.empty() ? "off" : "on") +
           " | from=" + (from_plugin_.empty() ? "-" : from_plugin_);
}

std::vector<std::string> SettingsWindow::page_ids() const {
    std::vector<std::string> out;
    for (auto& e : nav_entries_) out.push_back(e.id);
    return out;
}

void SettingsWindow::step_page(int step) {
    int n = (int)nav_rows_.size();
    if (n == 0) return;
    int sel = ((int)SendMessageW(nav_, LB_GETCURSEL, 0, 0) + step + n) % n;
    show_page(nav_rows_[(size_t)sel], true);
}

bool SettingsWindow::translate(MSG& msg) {
    // The color picker is a window of its own: Tab between its controls, Enter is OK, Esc is Cancel (#210).
    if (HWND p = picker_hwnd(); p && IsWindowVisible(p) && (msg.hwnd == p || IsChild(p, msg.hwnd)))
        return IsDialogMessageW(p, &msg);
    if (!IsWindowVisible(wnd_) || (msg.hwnd != wnd_ && !IsChild(wnd_, msg.hwnd))) return false;
    // Keyboard use shows the focus cues (arrows in the nav included).
    if (msg.message == WM_KEYDOWN && !focus_cues()) {
        SendMessageW(wnd_, WM_CHANGEUISTATE, MAKEWPARAM(UIS_CLEAR, UISF_HIDEFOCUS | UISF_HIDEACCEL), 0);
        InvalidateRect(nav_, nullptr, FALSE);
    }
    const bool ctrl = pressing_ctrl_ || GetKeyState(VK_CONTROL) < 0;
    if (msg.message == WM_SYSKEYDOWN && msg.wParam == VK_LEFT) {  // Alt+←, as in Windows' own Settings
        back();
        return true;
    }
    if (find_->key(msg, ctrl)) return true;
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_TAB && ctrl) {
        step_page(GetKeyState(VK_SHIFT) < 0 ? -1 : 1);
        return true;
    }
    // Tab and Shift+Tab between controls, arrows in the navigation; the page follows the focus (#244)
    if (enter_presses(msg)) return true;
    if (!IsDialogMessageW(wnd_, &msg)) return false;
    if (msg.message == WM_KEYDOWN)
        if (HWND focus = GetFocus())
            if (Page* page = Page::of(GetParent(focus))) page->keep_in_view(focus);
    return true;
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
            // Asked to draw in memory, a focused list draws its focused row on the screen instead, before the rest
            // shows: during a commit the row gets its ring with the others.
            if (committing_ && WindowFromDC(d->hDC)) return TRUE;
            bool known = d->itemID < nav_rows_.size();
            draw_and_commit(d->hDC, d->rcItem, [&](HDC mem) {
                DRAWITEMSTRUCT item = *d;
                item.hDC = mem;
                if (committing_ && GetFocus() == nav_ &&
                    (LRESULT)d->itemID == SendMessageW(nav_, LB_GETCARETINDEX, 0, 0))
                    item.itemState |= ODS_FOCUS;
                draw_nav_item(item, palette_, fonts_, known ? nav_entries_[(size_t)nav_rows_[d->itemID]].icon : 0,
                              false);
            });
            return TRUE;
        }
        if (d->hwndItem == back_ || d->hwndItem == up_ || d->hwndItem == all_plugins_) {
            draw_and_commit(d->hDC, d->rcItem, [&](HDC mem) {
                DRAWITEMSTRUCT link = *d;
                link.hDC = mem;
                draw_link(link);
            });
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
            int row = (int)SendMessageW(nav_, LB_GETCURSEL, 0, 0);
            if (row >= 0 && row < (int)nav_rows_.size()) show_page(nav_rows_[(size_t)row], true);
            return 0;
        }
        if (HIWORD(wp) == BN_CLICKED && (HWND)lp == back_) back();
        if (HIWORD(wp) == BN_CLICKED && (HWND)lp == up_) up();
        if (HIWORD(wp) == BN_CLICKED && (HWND)lp == all_plugins_) select_page(page_id::PLUGINS);
        return 0;
    case WM_APPCOMMAND:  // the mouse's back button (its controls and pages pass it up)
        if (GET_APPCOMMAND_LPARAM(lp) == APPCOMMAND_BROWSER_BACKWARD) {
            back();
            return TRUE;
        }
        return DefWindowProcW(wnd_, msg, wp, lp);
    case WM_CTLCOLORBTN:     // Windows wipes an owner-drawn button with it first: white, left to itself
    case WM_CTLCOLORSTATIC:  // labels and the read-only log: page background
        return color_control((HDC)wp, false);
    case WM_CTLCOLOREDIT:     // number inputs
    case WM_CTLCOLORLISTBOX:  // the font list when it drops down; the navigation is on the window's background
        return color_control((HDC)wp, (HWND)lp != nav_);
    case WM_ERASEBKGND:
        return 1;     // WM_PAINT fills it all
    case WM_PAINT: {  // the page's title, above it
        PAINTSTRUCT ps;
        HDC screen = BeginPaint(wnd_, &ps);
        draw_and_commit(screen, ps.rcPaint, [&](HDC dc) { paint_title(dc); });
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

void register_commands(commands::Dispatcher& commands, SettingsWindow& w, DebugWindow* debug) {
    using commands::Stage;
    using commands::USAGE;
    using Arg = const std::string&;
    auto add = [&commands](commands::Command c) {
        static const logging::Logger log("settings");
        std::string name = c.name;
        if (!commands.add(std::move(c))) LOG_ERROR(log, "a command is registered twice: %s", name.c_str());
    };
    // What the settings window was made with: fonts and frame (Windows 11 or 10 paths).
    add({"shell", "shell", Stage::Window, [&w](Arg) {
             const auto& f = w.fonts();
             return "ok text_font=" + narrow(f.text_face) + " | icon_font=" + narrow(f.icon_face) +
                    " | frame=" + (frame_is_mica() ? "mica" : "flat");
         }});
    // No argument: toggle, like Ctrl+Alt+U; close: as the window's close button.
    add({"settings", "settings [show|hide|close]", Stage::Window, [&w](Arg arg) {
             if (arg != "" && arg != "show" && arg != "hide" && arg != "close") return USAGE;
             if (arg == "close")
                 SendMessageW(w.hwnd(), WM_CLOSE, 0, 0);
             else
                 w.set_visible(arg == "" ? !w.visible() : arg == "show");
             return std::string("ok settings=") + (w.visible() ? "visible" : "hidden") +
                    " cues=" + (w.focus_cues() ? "shown" : "hidden");
         }});
    // A key press in the settings window.
    add({"settings-key", "settings-key <down|up|tab|esc|back|enter|ctrl+f|ctrl+e>", Stage::Window, [&w](Arg arg) {
             UINT vk = arg == "down"     ? VK_DOWN
                       : arg == "up"     ? VK_UP
                       : arg == "tab"    ? VK_TAB
                       : arg == "esc"    ? VK_ESCAPE
                       : arg == "back"   ? VK_BACK
                       : arg == "enter"  ? VK_RETURN
                       : arg == "ctrl+f" ? 'F'
                       : arg == "ctrl+e" ? 'E'
                                         : 0;
             if (!vk) return USAGE;
             w.press(vk, arg.rfind("ctrl+", 0) == 0);
             return std::string("ok");
         }});
    // The control the keyboard is in: its text, the name screen readers say, and whether it's in view (#244).
    add({"settings-focus", "settings-focus", Stage::Window, [](Arg) {
             wchar_t text[256] = L"";
             HWND focus = GetFocus();
             GetWindowTextW(focus, text, 256);
             RECT c{}, p{};
             GetWindowRect(focus, &c);
             GetClientRect(GetParent(focus), &p);
             MapWindowPoints(GetParent(focus), nullptr, (POINT*)&p, 2);
             bool in_view = c.top >= p.top && c.bottom <= p.bottom;
             return "ok focus=" + narrow(text) + " | in_view=" + (in_view ? "1" : "0");
         }});
    // The debug window; no argument: toggle.
    add({"debug", "debug [show|hide]", Stage::Window, [debug](Arg arg) {
             if (!debug) return std::string("err no debug window: start R-TP0 with --debug");
             if (arg != "" && arg != "show" && arg != "hide") return USAGE;
             debug->set_visible(arg == "" ? !debug->visible() : arg == "show");
             return std::string("ok debug=") + (debug->visible() ? "visible" : "hidden");
         }});
    add({"debug-log-has", "debug-log-has <text>", Stage::Window, [debug](Arg arg) {
             if (!debug) return std::string("err no debug window: start R-TP0 with --debug");
             return debug->log_contains(arg) ? std::string("ok") : "err not in the Log page: " + arg;
         }});
    // No argument: the page shown; next/prev: Ctrl+Tab; back: ←; up: the path's link.
    add({"settings-page", "settings-page [<name>|next|prev|back|up|path|list]", Stage::Window, [&w](Arg arg) {
             if (arg == "list") {
                 std::string out = "ok";
                 for (auto& n : w.page_ids()) out += (out == "ok" ? " " : " | ") + n;
                 return out;
             }
             if (arg == "path") return "ok " + w.page_heading();
             if (arg == "back") {
                 if (!w.back()) return std::string("err no page to go back to");
             } else if (arg == "up") {
                 if (!w.up()) return std::string("err this page has no parent");
             } else if (arg == "next" || arg == "prev")
                 w.step_page(arg == "next" ? 1 : -1);
             else if (!arg.empty() && !w.select_page(arg))
                 return "err unknown page: " + arg;
             return "ok page=" + w.page();
         }});
    // `settings-control <key>` reads a Subtitles page control, `... <key> <value>` types into it.
    add({"settings-control", "settings-control <key> [<value>]", Stage::Window, [&w](Arg arg) {
             size_t sp2 = arg.find(' ');
             std::string key = arg.substr(0, sp2), text;
             if (sp2 != std::string::npos && !w.set_control_text(key, arg.substr(sp2 + 1)))
                 return "err can't set control " + key + " to " + arg.substr(sp2 + 1);
             if (!w.control_text(key, text)) return "err unknown control: " + key;
             return "ok " + key + "=" + text;
         }});
    // No argument: report; `theme <system|light|dark|a theme file's name>` picks one.
    add({"theme", "theme [<id>]", Stage::Window, [&w](Arg arg) {
             if (!arg.empty() && !w.set_theme(arg)) return "err no theme " + arg + " (see `themes`)";
             return "ok theme=" + w.theme_id() + " name=" + w.theme_preset().name +
                    " dark=" + (w.dark() ? "true" : "false");
         }});
    // Every theme offered: `id=Name`, the picked one as `*id=Name*`.
    add({"themes", "themes", Stage::Window, [&w](Arg) {
             std::string out = "ok";
             auto item = [&](const std::string& id, const std::string& label) {
                 std::string it = id + "=" + label;
                 out += (out == "ok" ? " " : " | ") + (id == w.theme_id() ? "*" + it + "*" : it);
             };
             item("system", "Follow Windows");  // not shown: an IPC reply
             for (auto& t : w.themes()) item(t.id, t.name);
             return out;
         }});
    add({"picker",
         "picker open <color key>|mode [hsv|hsl|rgb]|type <field|a|hex> <text>|"  // not shown
         "click <x> <y>|state|ok|cancel",                                         // not shown
         Stage::Window, [&w](Arg arg) { return w.picker_command(arg); }});
    add({"scroll", "scroll <row|top|bottom>", Stage::Window, [&w](Arg arg) { return w.scroll(arg); }});
    add({"dropdown", "dropdown <row>", Stage::Window, [&w](Arg arg) { return w.dropdown(arg); }});
    // As shown, not recomputed.
    add({"home-setup", "home-setup", Stage::Window, [&w](Arg) { return w.home_setup(); }});
    add({"output", "output <name> on|off", Stage::Plugins, [&w](Arg arg) { return w.output_command(arg); }});
    add({"plugin-setting", "plugin-setting <plugin> <key> [<value>|--type <text>]", Stage::Window,
         [&w](Arg arg) { return w.plugin_setting(arg); }});
    add({"plugin-field", "plugin-field <plugin> <key>", Stage::Window, [&w](Arg arg) { return w.plugin_field(arg); }});
    add({"advanced", "advanced <plugin> [on|off|bottom]", Stage::Window, [&w](Arg arg) { return w.advanced(arg); }});
    add({"page", "page <plugin|home|speech model|subtitles|outputs>", Stage::Window,  // not shown
         [&w](Arg arg) { return w.page_rows(arg); }});
    // The folder/file dialogs' thread, never shown.
    add({"dialog-check", "dialog-check", Stage::Window, [](Arg) { return dialog_check(); }});
    add({"find", "find [<text>|clear]", Stage::Window, [&w](Arg arg) { return w.find(arg); }});
    add({"keys", "keys <plugin> <key>", Stage::Window, [&w](Arg arg) { return w.capture_keys(arg); }});
}

}  // namespace rty::app
