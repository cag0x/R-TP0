#pragma once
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

// The window behind Ctrl+Alt+U: a normal window with a Log page and a Settings page.
// Closing it only hides it. One instance: it is the logger's sink while it exists.
class DebugWindow {
public:
    // The Settings page edits `style` in place and calls on_style_changed after each edit.
    DebugWindow(HINSTANCE inst, render::Style& style, std::function<void()> on_style_changed,
                const logging::Logger& parent);
    ~DebugWindow();
    DebugWindow(const DebugWindow&) = delete;
    DebugWindow& operator=(const DebugWindow&) = delete;

    void set_visible(bool visible);
    std::function<void(bool)> on_visible;  // after it's shown or hidden (the subtitle's edit mode follows it)
    bool visible() const;
    bool select_tab(const std::string& name);  // a tab's name, any case: "log", "settings", a plugin page's title
    std::string tab() const;                   // lower case

    // A plugin's registered page becomes a tab after the app's own. Pages must be cleared before the plugins go.
    // The Outputs page lists router's outputs; its checkboxes turn them on and off. nullptr empties it.
    void set_outputs(outputs::Router* router);
    void refresh_outputs();  // after the router changed elsewhere
    // IPC `output <name> on|off`: clicks the output's checkbox. Returns the reply.
    std::string output_command(const std::string& arg);

    void add_plugin_page(const std::string& plugin, const plugins::SettingsPage& page);
    void clear_plugin_pages();
    // IPC `plugin-setting <plugin> <key> [value]`: reads, or sets as the user would. Returns the reply.
    std::string plugin_setting(const std::string& arg);
    void set_about(const std::wstring& text);  // the About page: version, license, notices
    // IPC `advanced <plugin> [on|off|bottom]`: a page's "Show advanced settings", read or ticked as the user would;
    // bottom scrolls the page to its end.
    std::string advanced(const std::string& arg);
    // A Choice field's list on a page, changed while it's up (see PluginPage::set_choices).
    bool set_choices(const std::string& plugin, const std::string& key, const std::vector<std::string>& choices);
    void sync_settings();  // refresh the Settings controls after the style changed elsewhere (IPC)

    // Light or dark, following the Windows app theme unless forced. mode: "system", "dark" or "light".
    bool set_theme_mode(const std::string& mode);
    std::string theme_mode() const { return theme_mode_; }
    bool dark() const { return dark_; }

    // For tests over IPC.
    bool log_contains(const std::string& text);
    HWND hwnd() const { return wnd_; }
    HWND picker_hwnd() const { return picker_ ? picker_->hwnd() : nullptr; }
    // `open <text_color|background_color>`, `mode [hsv|hsl|rgb]`, `type <field> <text>`, `click <x> <y>`,
    // `state`, `ok`, `cancel`. Returns the IPC reply.
    std::string picker_command(const std::string& arg);
    // key: font, an INT_FIELDS key or a COLOR_FIELDS key (as "#RRGGBB").
    bool control_text(const std::string& key, std::string& out) const;
    bool set_control_text(const std::string& key, const std::string& text);  // as if the user typed or picked it

private:
    struct IntControl {
        const render::IntField* field;
        HWND edit, spin;
    };
    struct ColorControl {
        const render::ColorField* field;
        HWND swatch, button;  // swatch: owner-drawn, the color over a checkerboard
    };

    static LRESULT CALLBACK wnd_proc(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK page_proc(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK tab_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    static LRESULT CALLBACK list_proc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    void paint_tabs();
    void apply_theme();
    LRESULT color_control(HDC dc, bool field);
    static void sink(const std::string& line);
    LRESULT handle(UINT, WPARAM, LPARAM);
    void build_settings_page(HINSTANCE inst);
    void on_command(WORD code, HWND control);
    void pick_color(ColorControl& c);
    void open_picker(const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
                     std::function<std::string(bool)> done);
    void apply_color(ColorControl& c, color::Rgba color, bool announce);
    Theme theme() const { return {dark_, text_rgb_, bg_rgb_, field_rgb_}; }
    void layout();
    void show_page(int index);
    std::vector<HWND> pages() const;  // in tab order
    void flush_log();

    logging::Logger log_;
    HINSTANCE inst_;
    render::Style& style_;
    std::function<void()> on_style_changed_;
    HWND wnd_ = nullptr, tabs_ = nullptr, log_page_ = nullptr, settings_page_ = nullptr;
    HWND about_page_ = nullptr, about_edit_ = nullptr;
    HWND log_edit_ = nullptr, font_combo_ = nullptr;
    HWND outputs_page_ = nullptr, outputs_list_ = nullptr;
    outputs::Router* outputs_ = nullptr;
    IntControl ints_[std::size(render::INT_FIELDS)]{};
    ColorControl colors_[std::size(render::COLOR_FIELDS)]{};
    HFONT ui_font_ = nullptr, mono_font_ = nullptr;
    std::string theme_mode_ = "system";
    bool dark_ = false;
    COLORREF text_rgb_ = 0, bg_rgb_ = 0, field_rgb_ = 0;  // field: inputs and the selected tab
    HBRUSH bg_brush_ = nullptr, field_brush_ = nullptr;
    std::unique_ptr<ColorPicker> picker_;
    std::function<std::string(bool)> picker_done_;  // logs the picked color when the picker closes; IPC reply
    int picker_id_ = 0;                             // tells a closed picker's late message apart from the open one's
    bool syncing_ = false;  // true while sync_settings writes controls: their change events are ours
    std::mutex pending_mutex_;
    std::string pending_;  // log lines waiting for the UI thread
    std::vector<std::unique_ptr<PluginPage>> plugin_pages_;
};

}  // namespace rty::app
