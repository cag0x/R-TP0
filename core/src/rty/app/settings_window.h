#pragma once
/// @file
/// The settings window (Ctrl+Alt+U, the tray icon): navigation on the left, a page per entry (issue #54's design).
#include <windows.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "rty/app/about_page.h"
#include "rty/app/home_page.h"
#include "rty/app/model_page.h"
#include "rty/app/plugin_page.h"
#include "rty/app/plugins_page.h"
#include "rty/app/color_picker.h"
#include "rty/app/commands.h"
#include "rty/app/shell.h"
#include "rty/app/outputs_page.h"
#include "rty/app/find_box.h"
#include "rty/app/subtitles_page.h"
#include "rty/core/logging.h"
#include "rty/core/render.h"
#include "rty/outputs/router.h"

namespace rty::app {

class DebugWindow;

/// @addtogroup app
/// @{

/// The window "R-TP0" behind Ctrl+Alt+U and the tray icon: the navigation on the left (Home, Subtitles, Listening,
/// Shortcuts, Plugins, About and help), the page on the right under its path ("Subtitles › Where subtitles go", the
/// parent a link) and ← Back. Every other page has a parent and is reached from it: Where subtitles go and output
/// plugins' pages under Subtitles, Speech model and detector or noise filter plugins' pages under Listening (nav v4).
/// Closing it only hides it.
class SettingsWindow {
public:
    /// Makes the window, hidden. The Settings page edits `style` in place and calls on_style_changed after each edit.
    /// @param inst The app's instance.
    /// @param style The subtitle style the Settings page edits.
    /// @param on_style_changed Called after each edit.
    /// @param parent The logger this window's own logger derives from.
    SettingsWindow(HINSTANCE inst, render::Style& style, std::function<void()> on_style_changed,
                   const logging::Logger& parent);
    /// Destroys the window; the logger stops sending lines to it.
    ~SettingsWindow();
    SettingsWindow(const SettingsWindow&) = delete;
    SettingsWindow& operator=(const SettingsWindow&) = delete;

    /// Shows or hides the window, then calls on_visible.
    /// @param visible True to show it.
    void set_visible(bool visible);
    std::function<void(bool)> on_visible;  ///< after it's shown or hidden (the subtitle's edit mode follows it)
    std::function<void()> on_closed;       ///< after the user closed it (it's only hidden: the app keeps running)
    std::function<void()> on_report;       ///< About and help's Report a problem: opens its window
    std::function<void()> on_run_setup;    ///< About and help's Set up again (the first run, issue #81)
    /// Whether it is shown.
    /// @return True if it is visible.
    bool visible() const;
    /// Whether focus cues (the navigation's focus ring) show: hidden when the window opens, shown after a key press.
    /// @return True if they show.
    bool focus_cues() const;
    /// A key press in the focused control, as if typed: it goes through translate() as the message loop does.
    /// @param vk The virtual key.
    /// @param ctrl As if Ctrl were held (Ctrl+F).
    void press(UINT vk, bool ctrl = false);
    /// Opens a page, as a click on its navigation row or a link to it does: Back returns to the page shown before.
    /// @param name A page's ID, any case: "home", "subtitles", "where subtitles go", a plugin page's title, its path
    ///        ("subtitles › echo output"), or an old name that still works ("speech detection": Listening).
    /// @param remember False for the page the window opens on: Back has nothing to go back to.
    /// @return False if there is no such page.
    bool select_page(const std::string& name, bool remember = true);
    /// ← Back (Alt+←, the mouse's back button): the page shown before.
    /// @return False if there's none.
    bool back();
    /// The path's link to the page's parent, as if clicked.
    /// @return False on a page in the navigation (it has no parent).
    bool up();
    /// The page shown.
    /// @return Its ID.
    std::string page() const;
    /// What's above the page, for IPC: its path, whether Back works, and the plugin it's from.
    /// @return `path=<path> | back=on|off | from=<plugin and version>` (from=- for the app's own pages).
    std::string page_heading() const;
    /// Every page's ID: each navigation entry, then the pages under it.
    /// @return The IDs.
    std::vector<std::string> page_ids() const;
    /// Switches to the next or previous navigation entry (Ctrl+Tab, Ctrl+Shift+Tab).
    /// @param step 1 or -1.
    void step_page(int step);
    /// The window's keyboard handling, for the message loop: Ctrl+Tab between pages, Tab between controls.
    /// @param msg A message from the queue.
    /// @return True if it was handled; the loop then skips it.
    bool translate(MSG& msg);
    /// Called after the theme changed, with the new colors (the debug window follows).
    std::function<void(const Palette&)> on_theme;
    /// Called after the theme changed, with the theme (its [subtitle] is "From the theme"), after on_theme.
    std::function<void(const presets::Preset&)> on_theme_preset;
    /// IPC `warning click|close|details`: Home's warning bar's button, ✕ or "Details", as the user would click it.
    /// @param which "button", "close" or "details".
    /// @return False if Home or the button isn't there.
    bool click_warning(const std::string& which) { return home_ && home_->click_warning(which); }
    /// Applies a setup picked on Home, by its id, as the tray does.
    std::function<void(const std::string&)> on_setup;
    /// What Speech model's cards ask the app; set before the engine's page comes.
    ModelSource model_source;
    /// Shows each model's status again (a download started or ended).
    void refresh_models() {
        if (models_) models_->refresh();
    }
    /// Speech model for an engine without a settings page of its own: its cards alone.
    /// @param plugin The engine plugin's name.
    /// @param models Its catalog.
    void add_model_page(const std::string& plugin, const std::vector<ModelCard>& models);
    /// The fonts of the shell, shared with the debug window.
    /// @return The fonts.
    const Fonts& fonts() const { return fonts_; }

    /// The "Where subtitles go" page shows the router's outputs; their switches turn them on and off.
    /// @param router The router, kept; nullptr removes the page.
    /// @param labels Each output's plain name and description (its plugin's Info), by name.
    void set_outputs(outputs::Router* router, std::map<std::string, OutputLabel> labels = {});
    void refresh_outputs();  ///< after the router changed elsewhere
    /// IPC `output <name> on|off`: clicks the output's switch.
    /// @param arg `<name> on|off`.
    /// @return The IPC reply.
    std::string output_command(const std::string& arg);

    /// Adds a plugin's settings page as a navigation row (see rebuild_nav for where).
    /// @param plugin The plugin's name.
    /// @param page The page it registered.
    /// @param models An engine's catalog: its page becomes Speech model, the cards above its fields.
    void add_plugin_page(const std::string& plugin, const plugins::SettingsPage& page,
                         const std::vector<ModelCard>& models = {});
    /// Removes every plugin page's row; call it before the plugins are unloaded.
    void clear_plugin_pages();
    /// IPC `plugin-setting <plugin> <key> [value]`: reads, or sets as the user would.
    /// @param arg `<plugin> <key> [value]`.
    /// @return The IPC reply.
    std::string plugin_setting(const std::string& arg);
    /// IPC `plugin-field <plugin> <key>`: how a field is described: type, label, description, group, unit, style,
    /// depends_on, primary, advanced, choices and their labels.
    /// @param arg `<plugin> <key>`.
    /// @return The IPC reply, `ok type=... | label=... | ...` or `err ...`.
    std::string plugin_field(const std::string& arg);
    /// Makes the Plugins page. Call after the plugin pages were added: its rows lead to them.
    /// @param setup What it shows; its page_of, go and switch_output are filled in here.
    void set_plugins(PluginsPage::Setup setup);
    /// The Plugins page, for IPC.
    /// @return It, or nullptr before set_plugins().
    PluginsPage* plugins_view() { return plugins_.get(); }
    /// Makes the About and help page.
    /// @param setup What it shows and where it keeps "Start with Windows".
    void set_about(AboutPage::Setup setup);
    /// The About and help page, for IPC.
    /// @return It, or nullptr before set_about().
    AboutPage* about() { return about_.get(); }
    /// The plugin pages' settings that can't say who the user is, for About's Copy details: toggles, numbers,
    /// choices, colors and shortcuts; no text, paths or the sound source (device names can hold a person's name).
    /// @return `<plugin>.<key>=<value>` lines.
    std::vector<std::string> plain_settings() const;
    /// IPC `advanced <plugin> [on|off|bottom]`: a page's "Show advanced settings", read or ticked as the user would;
    /// bottom scrolls the page to its end.
    /// @param arg `<plugin> [on|off|bottom]`.
    /// @return The IPC reply, `ok advanced=on|off` or `err ...`.
    std::string advanced(const std::string& arg);
    /// IPC `scroll <row|top|bottom>`: scrolls the page shown so a row's at the top, or to an end.
    /// @param arg A row's label (any case), top or bottom.
    /// @return The IPC reply.
    std::string scroll(const std::string& arg);
    /// IPC `dropdown <row>`: how the drop-down of a row on the page shown is drawn (Page::dropdown_state()).
    /// @param label The row's label.
    /// @return "ok box=32 item=36 ...", or an error.
    std::string dropdown(const std::string& label);
    /// IPC `home-setup`: what Home's "Use R-TP0 for" shows now, without refreshing it first.
    /// @return `ok <name>` or `err no Home page`.
    std::string home_setup() const;
    /// IPC `page <plugin>`: the rows a plugin's page shows now, as PluginPage::describe().
    /// @param plugin The plugin's name.
    /// @return The IPC reply, `ok <row> | <row> ...` or `err ...`.
    std::string page_rows(const std::string& plugin);
    /// IPC `find <text>`, `find clear`, `find open <n>`, `find focus`, `find`: Find a setting, as if typed into its box
    /// (or emptied), the n-th hit (from 1) opened as Enter does, or whether the keyboard is in the box.
    /// @param arg The text, `clear`, `open <n>`, `focus`, or "" for what's shown now.
    /// @return `ok <n> <hit> | <hit> ... | <footer>`, each hit `<name> (<place>)`; after `open`, `ok <page> row=<n>`;
    /// `ok focus=box|elsewhere`.
    std::string find(const std::string& arg);
    /// IPC `keys <plugin> <key>`: a shortcut's "Change…", as if clicked: its key chips take the next keys.
    /// @param arg `<plugin> <key>`.
    /// @return The IPC reply, `ok capturing button=Cancel` or `err ...`.
    std::string capture_keys(const std::string& arg);
    /// A Choice field's list on a page, changed while it's up (see PluginPage::set_choices).
    /// @param plugin The page's plugin.
    /// @param key The field's key.
    /// @param choices The new list.
    /// @param labels What the first choices show; the rest show themselves.
    /// @return False if there is no such page or field.
    bool set_choices(const std::string& plugin, const std::string& key, const std::vector<std::string>& choices,
                     const std::vector<std::string>& labels = {});
    void sync_settings();  ///< refresh the Subtitles page after the style changed elsewhere (IPC)
    /// The Subtitles page, for its Move and Reset.
    /// @return It.
    SubtitlesPage& subtitles_page() { return *subtitles_page_; }

    /// The themes to offer besides "system": built-in Light and Dark, then the theme files.
    /// @param themes Them; "light" and "dark" must be there.
    void set_themes(std::vector<presets::Preset> themes) {
        themes_ = std::move(themes);
        if (subtitles_page_) subtitles_page_->sync_themes();
    }
    /// The themes offered, without "system".
    /// @return Them.
    const std::vector<presets::Preset>& themes() const { return themes_; }
    /// Picks the theme: "system" (Light or Dark, following the Windows app theme) or a theme's id.
    /// @param id The theme.
    /// @return False if there's no such theme.
    bool set_theme(const std::string& id);
    /// The theme picked.
    /// @return "system" or a theme's id.
    std::string theme_id() const { return theme_id_; }
    /// The theme in use, with every token: for "system", Light or Dark.
    /// @return It.
    const presets::Preset& theme_preset() const { return theme_preset_; }
    /// The colors in use.
    /// @return They.
    const Palette& colors() const { return palette_; }

    /// The subtitle styles to offer, as id and label: "theme" (From the theme), the built-in ones, and "custom" only
    /// while the user's own changes are in use (greta: not a choice before that).
    /// @return Them, in order.
    std::vector<std::pair<std::string, std::string>> subtitle_styles() const;
    /// Picks a subtitle style: fills in its details, redraws the subtitle and saves the style.
    /// @param id "theme" or a built-in style's id.
    /// @return False if there's no such style.
    bool set_subtitle_style(const std::string& id);
    /// The subtitle style in use.
    /// @return The id picked last, or "custom" once a detail was changed by hand.
    std::string subtitle_style() const;
    /// Says which style was picked before, at start, without applying it (the details are already loaded).
    /// @param id What on_subtitle_style saved.
    void remember_subtitle_style(const std::string& id) { subtitle_style_id_ = id; }
    /// Called with the id after a style was picked, to keep it.
    std::function<void(const std::string&)> on_subtitle_style;
    /// The Subtitles page's preview: the subtitle in its current style over a plain scene (render::preview()).
    /// @param width Its width in pixels.
    /// @param height Its height in pixels.
    /// @param text The line it shows.
    /// @return The bitmap, which the caller owns; nullptr if it can't be made.
    HBITMAP preview(int width, int height, const wchar_t* text = render::PREVIEW_TEXT) const;
    /// The theme in use.
    /// @return True if it is dark.
    bool dark() const { return dark_; }

    /// The window's handle.
    /// @return The handle.
    HWND hwnd() const { return wnd_; }
    /// The color picker's handle, for screenshots.
    /// @return The handle, or nullptr if it isn't open.
    HWND picker_hwnd() const { return picker_ ? picker_->hwnd() : nullptr; }
    /// IPC `picker ...`: drives the color picker as the user would.
    /// @param arg `open <text_color|background_color>`, `mode [hsv|hsl|rgb]`, `type <field> <text>`,
    /// `click <x> <y>`, `state`, `ok` or `cancel`.
    /// @return The IPC reply.
    std::string picker_command(const std::string& arg);
    /// A Settings control's text.
    /// @param key font, an INT_FIELDS key or a COLOR_FIELDS key (as "#RRGGBB").
    /// @param out Gets the text.
    /// @return False if there is no such control.
    bool control_text(const std::string& key, std::string& out) const;
    /// Sets a Settings control as if the user typed or picked it.
    /// @param key As in control_text().
    /// @param text The text.
    /// @return False if there is no such control or the text isn't valid for it.
    bool set_control_text(const std::string& key, const std::string& text);

private:
    /// The main window's procedure; forwards to handle().
    /// @wndproc
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static LRESULT CALLBACK page_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    /// Works out the theme from theme_id_ (and the Windows app theme for "system") and recolors every control.
    void apply_theme();
    /// Answers WM_CTLCOLOR*: the theme's text and background.
    /// @param dc The control's device context.
    /// @param field True for an input (edit, list), false for a label.
    /// @return The background brush.
    LRESULT color_control(HDC dc, bool field);
    /// The main window's messages.
    /// @winmsg
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);
    void open_picker(const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
                     std::function<std::string(bool)> done);
    /// The theme, for the color picker.
    /// @return The colors in use.
    Theme theme() const { return {dark_, text_rgb_, bg_rgb_, field_rgb_}; }
    /// Fits the navigation and pages to the window's size.
    void layout();
    /// Refills the navigation from the pages there are, keeping the page shown.
    void rebuild_nav();
    /// Shows one page and hides the others; the navigation marks the entry it's under.
    /// @param index The page, in nav_entries_.
    /// @param remember Back returns to the page shown now.
    void show_page(int index, bool remember = false);
    /// The IDs of a page's path, from its navigation entry to itself.
    /// @param index The page, in nav_entries_.
    /// @return The IDs.
    std::vector<std::string> path_ids(int index) const;
    /// A page by ID, path of IDs or old ID.
    /// @param name Any case.
    /// @return Its place in nav_entries_, or -1.
    int page_index(const std::string& name) const;
    /// Draws ← Back, the path's parent link and "See all plugins".
    /// @param d The button's WM_DRAWITEM.
    void draw_link(const DRAWITEMSTRUCT& d);
    /// Paints the window's background and the page's title on it: the path and the plugin it's from.
    /// @param dc Where.
    void paint_title(HDC dc);
    /// Commits the menu, the header and the page in one step; Find's box and list stay as they are.
    void commit_all();
    /// Back's and the links' procedure: they draw in memory.
    /// @subclassproc
    static LRESULT CALLBACK link_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref);
    /// The path's parent link's procedure: tracks the mouse over it.
    /// @subclassproc
    static LRESULT CALLBACK up_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref);
    /// The x where the page's title starts, right of ← Back.
    /// @return It, in client pixels.
    int title_left() const;

    /// A page: a navigation entry, or one under another.
    struct NavEntry {
        std::string id;      ///< its ID (page_ids.h)
        std::wstring name;   ///< its name
        std::wstring title;  ///< its path, shown over it ("Subtitles › VRChat chatbox")
        wchar_t icon;        ///< its icon in the navigation; 0 for a page under another
        HWND page;           ///< the page
        int parent;          ///< the page it's under, in nav_entries_; -1 for a navigation entry
        std::string plugin;  ///< the plugin it's from, for the line under the title; "" for the app's own
    };

    logging::Logger log_;                            ///< this window's logger
    HINSTANCE inst_;                                 ///< the app's instance
    render::Style& style_;                           ///< the subtitle style the Settings page edits
    std::function<void()> on_style_changed_;         ///< called after each edit
    HWND wnd_ = nullptr;                             ///< the window
    Fonts fonts_;                                    ///< the shell's fonts
    Palette palette_;                                ///< the colors in use
    HWND nav_ = nullptr;                             ///< the navigation list
    std::unique_ptr<FindBox> find_;                  ///< Find a setting, above the navigation
    bool pressing_ctrl_ = false;                     ///< press() with Ctrl, as translate() sees it
    std::vector<NavEntry> nav_entries_;              ///< every page, each navigation entry before those under it
    std::vector<int> nav_rows_;                      ///< the navigation's rows: their pages in nav_entries_
    int current_ = -1;                               ///< the page shown, in nav_entries_
    std::vector<std::string> history_;               ///< the pages Back returns to, by ID, the last one last
    HWND back_ = nullptr;                            ///< ← Back, left of the title
    HWND up_ = nullptr;                              ///< the path's link to the parent page
    bool up_hot_ = false;                            ///< the mouse is over up_
    bool committing_ = false;                        ///< commit_all() is drawing
    HWND all_plugins_ = nullptr;                     ///< "See all plugins", on a plugin's page
    std::wstring from_;                              ///< "From the plugin Echo 1.0 · " on a plugin's page, else ""
    std::string from_plugin_;                        ///< "Echo 1.0" of it
    const plugins::Loader* loader_ = nullptr;        ///< from set_plugins(): each plugin's kind, name and version
    std::unique_ptr<OutputsPage> outputs_page_;      ///< "Where subtitles go", once there's a router
    outputs::Router* outputs_ = nullptr;             ///< the router the Outputs page shows, or nullptr
    std::unique_ptr<SubtitlesPage> subtitles_page_;  ///< the Subtitles page
    std::string theme_id_ = "system";                ///< "system" or a theme's id
    std::vector<presets::Preset> themes_ = presets::builtin_themes();  ///< the themes offered
    presets::Preset theme_preset_;                                     ///< the theme in use, every token
    std::string subtitle_style_id_ = "theme";                          ///< the subtitle style picked last
    bool dark_ = false;                                                ///< the theme in use is dark
    COLORREF text_rgb_ = 0;                                            ///< text
    COLORREF bg_rgb_ = 0;                                              ///< the window's background
    COLORREF field_rgb_ = 0;                                           ///< inputs
    HBRUSH bg_brush_ = nullptr;                                        ///< bg_rgb_ as a brush
    HBRUSH field_brush_ = nullptr;                                     ///< field_rgb_ as a brush
    std::unique_ptr<ColorPicker> picker_;                              ///< the open color picker, or nullptr
    std::function<std::string(bool)> picker_done_;  ///< logs the picked color when the picker closes; IPC reply
    int picker_id_ = 0;                             ///< tells a closed picker's late message apart from the open one's
    std::unique_ptr<ModelCards> models_;            ///< Speech model's cards, on model_engine_'s page or model_view_
    std::string model_engine_;                      ///< the engine whose page is Speech model
    Page::RowId certainty_row_ = -1;                ///< Listening's row for the voice model's certainty, or -1
    HWND certainty_ = nullptr;                      ///< its slider
    std::unique_ptr<Page> model_view_;              ///< Speech model for an engine without a page
    std::unique_ptr<HomePage> home_;  ///< Home, once the "input" page is there; made again as plugin pages come
    std::vector<std::unique_ptr<PluginPage>> plugin_pages_;  ///< in the order they were added
    std::unique_ptr<AboutPage> about_;                       ///< the About and help page, from set_about()
    std::unique_ptr<PluginsPage> plugins_;                   ///< the Plugins page, from set_plugins()
};

/// Registers the settings window's commands (#281): `settings`, its pages, controls, themes and the debug window's
/// (docs/pages/ipc.md).
/// @param commands The dispatcher.
/// @param window The settings window; it outlives the dispatcher's use.
/// @param debug The debug window, or null without `--debug`.
void register_commands(commands::Dispatcher& commands, SettingsWindow& window, DebugWindow* debug);

/// @}

}  // namespace rty::app
