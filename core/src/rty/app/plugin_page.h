#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/color_picker.h"
#include "rty/core/logging.h"
#include "rty/plugins/plugin_api.h"

namespace rty::app {

// A plugin's registered settings page, drawn as a debug window tab with the same controls as the Settings page.
// Values reach the plugin's on_change only after plugins::check_value passed. Must be destroyed before the plugin.
class PluginPage {
public:
    // Opens the shared color picker. live: every change while it's open (the original again on Cancel).
    // done: called once it closes, returns "key=value" for the IPC reply.
    using PickColor = std::function<void(const std::wstring& title, color::Rgba initial,
                                         std::function<void(color::Rgba)> live, std::function<std::string(bool)> done)>;

    PluginPage(HINSTANCE inst, HWND parent, HFONT font, const std::string& plugin, const plugins::SettingsPage& page,
               PickColor pick_color, const logging::Logger& parent_log);
    ~PluginPage();
    PluginPage(const PluginPage&) = delete;
    PluginPage& operator=(const PluginPage&) = delete;

    HWND hwnd() const { return wnd_; }
    const std::string& plugin() const { return plugin_; }
    const std::string& title() const { return page_.title; }

    bool on_command(WORD code, HWND control);                     // false: not one of this page's controls
    bool draw_item(const DRAWITEMSTRUCT& d, const Theme& theme);  // false: not one of this page's swatches
    void apply_theme(const wchar_t* explorer, const wchar_t* cfd);

    // For IPC: read a value, or set one as if the user entered it.
    bool get(const std::string& key, std::string& out) const;
    bool set(const std::string& key, const std::string& value, std::string& why);
    // A Choice field's list, changed while the page is up (devices come and go). The current value stays in the list
    // even if it's not among choices, so a pick isn't lost while its device is away.
    bool set_choices(const std::string& key, std::vector<std::string> choices);
    // "Show advanced settings": fields marked advanced are hidden until it's ticked. has_advanced: the page has any.
    bool has_advanced() const { return advanced_box_ != nullptr; }
    bool advanced() const { return advanced_; }
    void set_advanced(bool on);
    void on_scroll(UINT msg, WPARAM wp);  // WM_VSCROLL, WM_MOUSEWHEEL: a page taller than the window scrolls
    void arrange();                       // stacks the shown rows (advanced ones only when ticked), scrolled

private:
    struct Row {
        const plugins::Field* field;
        HWND label = nullptr;
        HWND control = nullptr;  // edit, checkbox, combo, or the color swatch
        HWND extra = nullptr;    // Int: the up/down arrows; Color: the "Change…" button
        std::string value;
    };
    void show(Row& row);  // puts row.value into its control
    void apply(Row& row, const std::string& value, bool announce);
    std::string read(const Row& row) const;  // what the control holds now

    logging::Logger log_;
    std::string plugin_;
    plugins::SettingsPage page_;
    PickColor pick_color_;
    HWND wnd_ = nullptr;
    std::vector<Row> rows_;
    HWND advanced_box_ = nullptr, advanced_label_ = nullptr;
    bool advanced_ = false;
    int scroll_ = 0;        // pixels scrolled down
    bool syncing_ = false;  // true while show() writes controls: their change events are ours
};

}  // namespace rty::app
