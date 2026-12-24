#pragma once
/// @file
/// A plugin's settings page, built from its fields.
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/color_picker.h"
#include "rty/app/controls.h"
#include "rty/core/logging.h"
#include "rty/plugins/plugin_api.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// Runs work on a short-lived thread in a single-threaded COM apartment (what Windows' folder and file dialogs need),
/// pumping this thread's messages until it ends, so the app's windows keep answering. The main thread stays out of
/// COM's single-threaded mode, which the audio capture needs to reopen a lost device (miniaudio's WASAPI). If the app
/// quits meanwhile, the work's windows get WM_CLOSE and the quit is posted again.
/// @param work What to run on that thread.
/// @return false if the app quit meanwhile.
bool on_dialog_thread(const std::function<void()>& work);

/// IPC `dialog-check`: makes a folder dialog on that thread without showing it, and reports both threads' COM modes.
/// @return "ok dialog=made|failed thread=sta|... main=mta|none|sta".
std::string dialog_check();

/// A plugin's registered settings page, built from its fields with the page kit (controls.h): groups by
/// Field::group, one row per field with its description under the label, nested rows by depends_on, and the
/// advanced fields after the page's "Show advanced settings". Values reach the plugin's on_change only after
/// plugins::check_value passed. Must be destroyed before the plugin.
class PluginPage {
public:
    /// Opens the shared color picker. live: every change while it's open (the original again on Cancel).
    /// done: called once it closes, returns "key=value" for the IPC reply.
    using PickColor = std::function<void(const std::wstring& title, color::Rgba initial,
                                         std::function<void(color::Rgba)> live, std::function<std::string(bool)> done)>;

    /// Makes the page and a row per field, showing the fields' current values.
    /// @param inst The app's instance.
    /// @param parent The settings window, the page's parent.
    /// @param fonts The shell's fonts; must outlive the page.
    /// @param palette The colors.
    /// @param plugin The plugin's name.
    /// @param page The page the plugin registered; copied.
    /// @param pick_color Opens the color picker for a Color field.
    /// @param parent_log The logger this one derives from.
    /// @param extra Adds the app's own rows (Speech model's cards): called with false before the fields, with true
    /// before the advanced ones; nullptr for none.
    /// @param extra_advanced Whether @p extra adds advanced rows, so the page has the advanced toggle.
    /// @param primary_on_home Home shows this plugin's primary Choice fields (it's the speech model's engine), so this
    /// page leaves them out; every other field, primary or not, is shown here (#245).
    /// @param after_field Adds the app's own rows after a field's row (Listening: the voice model's certainty under
    /// Find speech by): called with the field's key and its row after each normal field; nullptr for none.
    PluginPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, const std::string& plugin,
               const plugins::SettingsPage& page, PickColor pick_color, const logging::Logger& parent_log,
               const std::function<void(Page&, bool advanced)>& extra = nullptr, bool extra_advanced = false,
               bool primary_on_home = false,
               const std::function<void(Page&, const std::string& key, Page::RowId row)>& after_field = nullptr);
    PluginPage(const PluginPage&) = delete;
    PluginPage& operator=(const PluginPage&) = delete;

    /// The page's window.
    /// @return The handle.
    HWND hwnd() const { return view_.hwnd(); }
    /// The plugin the page belongs to.
    /// @return Its name.
    const std::string& plugin() const { return plugin_; }
    /// The page as the plugin registered it: its fields.
    /// @return It.
    const plugins::SettingsPage& page() const { return page_; }
    /// The page's title in the navigation.
    /// @return The title.
    const std::string& title() const { return page_.title; }
    /// The page's layout, for IPC and tests.
    /// @return Its rows, as Page::describe().
    std::vector<std::string> describe() const { return view_.describe(); }
    /// Follows a theme change.
    /// @param palette The new colors.
    void set_palette(const Palette& palette) { view_.set_palette(palette); }
    /// The page kit's page, for the rows the app adds to it (after_field).
    /// @return It.
    Page& view() { return view_; }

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
    /// Types into a field's box as a user would, then leaves the box (IPC `plugin-setting ... --type`, for tests).
    /// @param key The field's key.
    /// @param text What is typed.
    /// @param box Gets what the box shows after it was left.
    /// @return False if there's no such field on this page, or it isn't a box to type in.
    bool type(const std::string& key, const std::string& text, std::string& box);
    /// A Choice field's list, changed while the page is up (devices come and go). The current value stays in the list
    /// even if it's not among choices, so a pick isn't lost while its device is away.
    /// @param key The field's key.
    /// @param choices The new list.
    /// @param labels What the first choices show (the rest show themselves); replaces the old list's labels.
    /// @return False if there is no such Choice field.
    bool set_choices(const std::string& key, std::vector<std::string> choices, std::vector<std::string> labels = {});
    /// Greys a field's row out while it does nothing, or makes it active again (Listening: rows only Loudness uses).
    /// @param key The field's key.
    /// @param on Active.
    /// @param why Added to its description while greyed out: why it does nothing.
    /// @return False if there is no such field.
    bool set_active(const std::string& key, bool on, const std::string& why);
    /// Shows or hides a field's row (Listening: the loudness detector's own group while the voice model decides).
    /// @param key The field's key.
    /// @param shown Shown.
    /// @return False if there is no such field.
    bool show_field(const std::string& key, bool shown);
    /// Whether the page has advanced fields, so "Show advanced settings".
    /// @return True if it has.
    bool has_advanced() const { return view_.has_advanced(); }
    /// Whether the advanced settings are shown.
    /// @return True if they are.
    bool advanced() const { return view_.advanced(); }
    /// Shows or hides the advanced settings, as the toggle does.
    /// @param on True to show them.
    void set_advanced(bool on) { view_.set_advanced(on); }
    /// A shortcut's "Change…", as if clicked.
    /// @param key The Hotkey field's key.
    /// @param button Gets the button's text now ("Cancel").
    /// @return False if there is no such Hotkey field.
    bool capture_keys(const std::string& key, std::string& button);
    /// The fields shown on Home instead of here: the speech model engine's primary Choice fields (its languages).
    /// @return Them, in page order.
    std::vector<const plugins::Field*> primary_fields() const;
    /// Whether Home shows a field instead of this page.
    /// @param f One of the page's fields.
    /// @return True for a primary Choice field of the speech model's engine.
    bool on_home(const plugins::Field& f) const {
        return on_home_ && f.primary && f.type == plugins::Field::Type::Choice;
    }
    /// Called after a value or a Choice's list changed, whoever changed it (the page, IPC, a shortcut), with the
    /// field's key: Home follows the fields it shows.
    std::function<void(const std::string& key)> on_update;
    /// Scrolls to the end, as the user would.
    void scroll_to_bottom() { view_.scroll_to_bottom(); }
    /// Shows another page's shortcuts (its Hotkey fields) here too, under its title: the same settings, kept in step
    /// both ways (the Shortcuts page lists every plugin's; greta, N6). Both pages must live as long as each other.
    /// @param other The page with the shortcuts.
    void link_hotkeys(PluginPage& other);

private:
    /// A field's row: its control and its value.
    struct Row {
        const plugins::Field* field;  ///< the field, in page_
        HWND control = nullptr;       ///< toggle, drop-down, slider, number box, edit, swatch, hotkey or path text
        Page::RowId id = -1;          ///< its row in the page
        std::string value;            ///< the value the plugin has
    };
    /// Adds a field's row and controls to the page.
    /// @param row The row; its control is set.
    /// @param parent The row it's nested under, or -1.
    /// @return Its row in the page.
    Page::RowId build(Row& row, Page::RowId parent);
    /// Puts row.value into its control.
    /// @param row The row.
    void show(Row& row);
    /// Checks a value the user entered and gives it to the plugin; a half-typed or invalid one is kept back.
    /// @param row The row.
    /// @param value The value.
    void entered(Row& row, const std::string& value);
    /// Keeps a value the caller has checked and gives it to the plugin's on_change; nothing if it's unchanged.
    /// @param row The row.
    /// @param value The value.
    /// @param announce True to log the change.
    void apply(Row& row, const std::string& value, bool announce);
    /// Opens Windows' folder or file dialog for a Folder or File field.
    /// @param row The row.
    void browse(Row& row);

    logging::Logger log_;                                   ///< the page's logger
    std::string plugin_;                                    ///< the plugin's name
    plugins::SettingsPage page_;                            ///< the page, copied from the plugin
    PickColor pick_color_;                                  ///< opens the color picker
    Page view_;                                             ///< the page's window and controls
    std::vector<std::pair<std::string, HWND>> link_chips_;  ///< link_hotkeys(): "<plugin>/<key>" and its chips
    std::vector<Row> rows_;  ///< a row per field, in page order; doesn't reallocate after the constructor
    bool syncing_ = false;   ///< true while show() writes controls: their change events are ours
    bool on_home_ = false;   ///< Home shows the primary Choice fields: see on_home()
};

/// @}

}  // namespace rty::app
