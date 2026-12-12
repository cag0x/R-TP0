#pragma once
/// @file
/// A plugin's settings page as a debug window tab.
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/color_picker.h"
#include "rty/core/logging.h"
#include "rty/plugins/plugin_api.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// A plugin's registered settings page, drawn as a debug window tab with the same controls as the Settings page.
/// Values reach the plugin's on_change only after plugins::check_value passed. Must be destroyed before the plugin.
class PluginPage {
public:
    /// Opens the shared color picker. live: every change while it's open (the original again on Cancel).
    /// done: called once it closes, returns "key=value" for the IPC reply.
    using PickColor = std::function<void(const std::wstring& title, color::Rgba initial,
                                         std::function<void(color::Rgba)> live, std::function<std::string(bool)> done)>;

    /// Makes the page's window and a row of controls per field, showing the fields' current values.
    /// @param inst The app's instance.
    /// @param parent The debug window, the page's parent.
    /// @param font The controls' font.
    /// @param plugin The plugin's name.
    /// @param page The page the plugin registered; copied.
    /// @param pick_color Opens the color picker for a Color field.
    /// @param parent_log The logger this one derives from.
    PluginPage(HINSTANCE inst, HWND parent, HFONT font, const std::string& plugin, const plugins::SettingsPage& page,
               PickColor pick_color, const logging::Logger& parent_log);
    /// Destroys the page's window.
    ~PluginPage();
    PluginPage(const PluginPage&) = delete;
    PluginPage& operator=(const PluginPage&) = delete;

    /// The page's window.
    /// @return The handle.
    HWND hwnd() const { return wnd_; }
    /// The plugin the page belongs to.
    /// @return Its name.
    const std::string& plugin() const { return plugin_; }
    /// The page's tab title.
    /// @return The title.
    const std::string& title() const { return page_.title; }

    /// A WM_COMMAND the debug window passes on.
    /// @param code The notification code.
    /// @param control The control.
    /// @return False if it isn't one of this page's controls.
    bool on_command(WORD code, HWND control);
    /// A WM_DRAWITEM the debug window passes on: draws a color swatch.
    /// @param d The item.
    /// @param theme The colors.
    /// @return False if it isn't one of this page's swatches.
    bool draw_item(const DRAWITEMSTRUCT& d, const Theme& theme);
    /// Recolors the controls with Windows' theme styles.
    /// @param explorer The scrollbars' and buttons' style, nullptr for the default.
    /// @param cfd The edit boxes' and lists' style, nullptr for the default.
    void apply_theme(const wchar_t* explorer, const wchar_t* cfd);

    /// For IPC: reads a value.
    /// @param key The field's key.
    /// @param out Gets the value.
    /// @return False if there is no such field.
    bool get(const std::string& key, std::string& out) const;
    /// A field of the page, as registered.
    /// @param key The field's key.
    /// @return The field, or nullptr if there is none.
    const plugins::Field* field(const std::string& key) const;
    /// For IPC: sets a value as if the user entered it.
    /// @param key The field's key.
    /// @param value The value.
    /// @param why What's wrong, on failure.
    /// @return False if there is no such field or the value isn't valid.
    bool set(const std::string& key, const std::string& value, std::string& why);
    /// A Choice field's list, changed while the page is up (devices come and go). The current value stays in the list
    /// even if it's not among choices, so a pick isn't lost while its device is away. Its choice_labels are dropped:
    /// they named the old list.
    /// @param key The field's key.
    /// @param choices The new list.
    /// @return False if there is no such Choice field.
    bool set_choices(const std::string& key, std::vector<std::string> choices);
    /// "Show advanced settings": fields marked advanced are hidden until it's ticked.
    /// @return True if the page has advanced fields, so the checkbox.
    bool has_advanced() const { return advanced_box_ != nullptr; }
    /// Whether "Show advanced settings" is ticked.
    /// @return True if it is.
    bool advanced() const { return advanced_; }
    /// Ticks or clears "Show advanced settings", as the user would.
    /// @param on True to tick it.
    void set_advanced(bool on);
    /// Scrolls a page taller than the window.
    /// @param msg WM_VSCROLL or WM_MOUSEWHEEL.
    /// @param wp The message's WPARAM.
    void on_scroll(UINT msg, WPARAM wp);
    void arrange();  ///< stacks the shown rows (advanced ones only when ticked), scrolled

private:
    /// A field's row: its label and controls, and its value.
    struct Row {
        const plugins::Field* field;  ///< the field, in page_
        HWND label = nullptr;         ///< the field's label
        HWND control = nullptr;       ///< edit, checkbox, combo, or the color swatch
        HWND extra = nullptr;         ///< Int: the up/down arrows; Color: the "Change…" button
        HWND unit = nullptr;          ///< Int: its unit after the arrows ("ms"), or nullptr
        std::string value;            ///< the value the plugin has
    };
    /// Puts row.value into its control.
    /// @param row The row.
    void show(Row& row);
    /// Keeps a value the caller has checked and gives it to the plugin's on_change; nothing if it's unchanged.
    /// @param row The row.
    /// @param value The value.
    /// @param announce True to log the change.
    void apply(Row& row, const std::string& value, bool announce);
    /// What a row's control holds now.
    /// @param row The row.
    /// @return The value, as text.
    std::string read(const Row& row) const;

    logging::Logger log_;            ///< the page's logger
    std::string plugin_;             ///< the plugin's name
    plugins::SettingsPage page_;     ///< the page, copied from the plugin
    PickColor pick_color_;           ///< opens the color picker
    HWND wnd_ = nullptr;             ///< the page's window
    std::vector<Row> rows_;          ///< a row per field, in page order
    HWND advanced_box_ = nullptr;    ///< "Show advanced settings", or nullptr if no field is advanced
    HWND tooltip_ = nullptr;         ///< shows each field's description over its label and control
    int label_w_ = 170;              ///< the label column's width: the longest label's, at least 170 at 100 %
    HWND advanced_label_ = nullptr;  ///< its label
    bool advanced_ = false;          ///< it's ticked
    int scroll_ = 0;                 ///< pixels scrolled down
    bool syncing_ = false;           ///< true while show() writes controls: their change events are ours
};

/// @}

}  // namespace rty::app
