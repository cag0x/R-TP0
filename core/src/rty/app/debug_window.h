#pragma once
/// @file
/// The debug window (Ctrl+Alt+U): the Input, Settings and Outputs tabs, a tab per plugin page, the Log and About.
#include <windows.h>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "rty/app/plugin_page.h"
#include "rty/app/color_picker.h"
#include "rty/core/logging.h"
#include "rty/core/render.h"
#include "rty/outputs/router.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// The window behind Ctrl+Alt+U: a normal window with a Log page and a Settings page.
/// Closing it only hides it. One instance: it is the logger's sink while it exists.
class DebugWindow {
public:
    /// Makes the window, hidden. The Settings page edits `style` in place and calls on_style_changed after each edit.
    /// @param inst The app's instance.
    /// @param style The subtitle style the Settings page edits.
    /// @param on_style_changed Called after each edit.
    /// @param parent The logger this window's own logger derives from.
    DebugWindow(HINSTANCE inst, render::Style& style, std::function<void()> on_style_changed,
                const logging::Logger& parent);
    /// Destroys the window; the logger stops sending lines to it.
    ~DebugWindow();
    DebugWindow(const DebugWindow&) = delete;
    DebugWindow& operator=(const DebugWindow&) = delete;

    /// Shows or hides the window, then calls on_visible.
    /// @param visible True to show it.
    void set_visible(bool visible);
    std::function<void(bool)> on_visible;  ///< after it's shown or hidden (the subtitle's edit mode follows it)
    /// Whether it is shown.
    /// @return True if it is visible.
    bool visible() const;
    /// Switches to a tab.
    /// @param name A tab's name, any case: "log", "settings", a plugin page's title.
    /// @return False if there is no such tab.
    bool select_tab(const std::string& name);
    /// The tab shown.
    /// @return Its name, lower case.
    std::string tab() const;

    /// A plugin's registered page becomes a tab after the app's own. Pages must be cleared before the plugins go.
    /// The Outputs page lists router's outputs; its checkboxes turn them on and off.
    /// @param router The router, kept; nullptr empties the page.
    void set_outputs(outputs::Router* router);
    void refresh_outputs();  ///< after the router changed elsewhere
    /// IPC `output <name> on|off`: clicks the output's checkbox.
    /// @param arg `<name> on|off`.
    /// @return The IPC reply.
    std::string output_command(const std::string& arg);

    /// Adds a plugin's settings page as a tab, after the app's own.
    /// @param plugin The plugin's name.
    /// @param page The page it registered.
    void add_plugin_page(const std::string& plugin, const plugins::SettingsPage& page);
    /// Removes every plugin page's tab; call it before the plugins are unloaded.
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
    /// Sets the About page's text.
    /// @param text Version, license, notices.
    void set_about(const std::wstring& text);
    /// IPC `advanced <plugin> [on|off|bottom]`: a page's "Show advanced settings", read or ticked as the user would;
    /// bottom scrolls the page to its end.
    /// @param arg `<plugin> [on|off|bottom]`.
    /// @return The IPC reply, `ok advanced=on|off` or `err ...`.
    std::string advanced(const std::string& arg);
    /// A Choice field's list on a page, changed while it's up (see PluginPage::set_choices).
    /// @param plugin The page's plugin.
    /// @param key The field's key.
    /// @param choices The new list.
    /// @return False if there is no such page or field.
    bool set_choices(const std::string& plugin, const std::string& key, const std::vector<std::string>& choices);
    void sync_settings();  ///< refresh the Settings controls after the style changed elsewhere (IPC)

    /// Light or dark, following the Windows app theme unless forced.
    /// @param mode "system", "dark" or "light".
    /// @return False for any other mode.
    bool set_theme_mode(const std::string& mode);
    /// The theme mode set.
    /// @return "system", "dark" or "light".
    std::string theme_mode() const { return theme_mode_; }
    /// The theme in use.
    /// @return True if it is dark.
    bool dark() const { return dark_; }

    /// For tests over IPC: whether the Log page shows a text.
    /// @param text The text.
    /// @return True if a log line contains it.
    bool log_contains(const std::string& text);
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
    /// A number on the Settings page: an edit box with up/down arrows.
    struct IntControl {
        const render::IntField* field;  ///< the style field it edits
        HWND edit;                      ///< the number
        HWND spin;                      ///< the up/down arrows
    };
    /// A color on the Settings page: a swatch and a button that opens the picker.
    struct ColorControl {
        const render::ColorField* field;  ///< the style field it edits
        HWND swatch;                      ///< owner-drawn, the color over a checkerboard
        HWND button;                      ///< opens the color picker
    };

    /// An on/off setting on the Settings page: a checkbox.
    struct BoolControl {
        const render::BoolField* field;  ///< the style field it edits
        HWND check;                      ///< the checkbox
    };

    /// The main window's procedure; forwards to handle().
    /// @wndproc
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static LRESULT CALLBACK page_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static LRESULT CALLBACK tab_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref);
    static LRESULT CALLBACK list_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref);
    /// Draws the tab strip in dark mode, which the tab control has no style for.
    void paint_tabs();
    /// Works out light or dark from theme_mode_ and recolors every control.
    void apply_theme();
    /// Answers WM_CTLCOLOR*: the theme's text and background.
    /// @param dc The control's device context.
    /// @param field True for an input (edit, list), false for a label.
    /// @return The background brush.
    LRESULT color_control(HDC dc, bool field);
    static void sink(const std::string& line);
    /// The main window's messages.
    /// @winmsg
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);
    /// Makes the Settings page's controls from the style fields.
    /// @param inst The app's instance.
    void build_settings_page(HINSTANCE inst);
    /// A WM_COMMAND from a Settings control.
    /// @param code The notification code.
    /// @param control The control.
    void on_command(WORD code, HWND control);
    void pick_color(ColorControl& c);
    void open_picker(const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
                     std::function<std::string(bool)> done);
    /// Sets a color field in the style and its swatch.
    /// @param c The control.
    /// @param color The color.
    /// @param announce True to log it and call on_style_changed_.
    void apply_color(ColorControl& c, color::Rgba color, bool announce);
    /// The theme, for the color picker.
    /// @return The colors in use.
    Theme theme() const { return {dark_, text_rgb_, bg_rgb_, field_rgb_}; }
    /// Fits the tabs and pages to the window's size.
    void layout();
    /// Shows one page and hides the others.
    /// @param index The page's tab index.
    void show_page(int index);
    /// Every page.
    /// @return The pages' windows, in tab order.
    std::vector<HWND> pages() const;
    void flush_log();

    logging::Logger log_;                                     ///< this window's logger
    HINSTANCE inst_;                                          ///< the app's instance
    render::Style& style_;                                    ///< the subtitle style the Settings page edits
    std::function<void()> on_style_changed_;                  ///< called after each edit
    HWND wnd_ = nullptr;                                      ///< the window
    HWND tabs_ = nullptr;                                     ///< the tab control
    HWND log_page_ = nullptr;                                 ///< the Log page
    HWND settings_page_ = nullptr;                            ///< the Settings page
    HWND about_page_ = nullptr;                               ///< the About page
    HWND about_edit_ = nullptr;                               ///< the About page's read-only text
    HWND log_edit_ = nullptr;                                 ///< the Log page's read-only text
    HWND font_combo_ = nullptr;                               ///< the Settings page's font list
    HWND outputs_page_ = nullptr;                             ///< the Outputs page
    HWND outputs_list_ = nullptr;                             ///< the Outputs page's list, a checkbox per output
    outputs::Router* outputs_ = nullptr;                      ///< the router the Outputs page shows, or nullptr
    IntControl ints_[std::size(render::INT_FIELDS)]{};        ///< one per number field
    ColorControl colors_[std::size(render::COLOR_FIELDS)]{};  ///< one per color field
    BoolControl bools_[std::size(render::BOOL_FIELDS)]{};     ///< one per on/off field
    HFONT ui_font_ = nullptr;                                 ///< the controls' font
    HFONT mono_font_ = nullptr;                               ///< the Log page's font
    std::string theme_mode_ = "system";                       ///< "system", "dark" or "light"
    bool dark_ = false;                                       ///< the theme in use is dark
    COLORREF text_rgb_ = 0;                                   ///< text
    COLORREF bg_rgb_ = 0;                                     ///< the window's background
    COLORREF field_rgb_ = 0;                                  ///< inputs and the selected tab
    HBRUSH bg_brush_ = nullptr;                               ///< bg_rgb_ as a brush
    HBRUSH field_brush_ = nullptr;                            ///< field_rgb_ as a brush
    std::unique_ptr<ColorPicker> picker_;                     ///< the open color picker, or nullptr
    std::function<std::string(bool)> picker_done_;  ///< logs the picked color when the picker closes; IPC reply
    int picker_id_ = 0;                             ///< tells a closed picker's late message apart from the open one's
    bool syncing_ = false;      ///< true while sync_settings writes controls: their change events are ours
    std::mutex pending_mutex_;  ///< guards pending_
    std::string pending_;       ///< log lines waiting for the UI thread
    std::vector<std::unique_ptr<PluginPage>> plugin_pages_;  ///< in tab order
};

/// @}

}  // namespace rty::app
