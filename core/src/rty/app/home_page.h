#pragma once
/// @file
/// The Home page (issue #79): start and stop, the sound to listen to, the engine's languages, and links to the
/// pages people look for next. A view over the "input" page's fields and the engine's primary ones, which keep the
/// values (and IPC `plugin-setting input ...`).
/// @ingroup app
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/controls.h"
#include "rty/app/plugin_page.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// Home: built on the kit from the "input" page and the chosen engine's page.
class HomePage {
public:
    /// Finds a plugin's settings page, or nullptr.
    using FindPage = std::function<PluginPage*(const std::string& plugin)>;

    /// Makes the page (hidden).
    /// @param inst The app.
    /// @param parent The settings window.
    /// @param fonts The shell's fonts; must outlive the page.
    /// @param palette The colors.
    /// @param input The "input" page: source, engine, model, listen. Must outlive this page.
    /// @param find Finds the engine's page, for its languages (Field::primary).
    /// @param go Shows a page of the settings window by its name ("speech detection").
    HomePage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, PluginPage& input, FindPage find,
             std::function<void(const std::string&)> go);
    /// Stops following the pages it shows.
    ~HomePage();
    HomePage(const HomePage&) = delete;
    HomePage& operator=(const HomePage&) = delete;

    /// The page's window.
    /// @return It.
    HWND hwnd() const { return view_.hwnd(); }
    /// Follows a theme change.
    /// @param palette The new colors.
    void set_palette(const Palette& palette) { view_.set_palette(palette); }
    /// The page's rows, for IPC and tests.
    /// @return Them, as Page::describe().
    std::vector<std::string> describe() const;

private:
    /// A drop-down showing a field of a plugin page.
    struct Choice {
        PluginPage* page;  ///< the page keeping the value
        std::string key;   ///< the field
        HWND control;      ///< the drop-down
    };
    /// Shows the values the pages have now: the Start card, the drop-downs.
    void refresh();
    /// Adds a drop-down for a Choice field of a page, picking writes the field.
    /// @param page The page.
    /// @param f The field.
    void add_choice(PluginPage& page, const plugins::Field& f);

    Page view_;                                   ///< the page's window and rows
    PluginPage& input_;                           ///< source, listen
    PluginPage* engine_ = nullptr;                ///< the chosen engine's page, or nullptr
    Page::RowId start_ = -1;                      ///< "R-TP0 is off" / "Listening", with Start or Stop
    HWND start_button_ = nullptr;                 ///< Start or Stop
    std::wstring shortcut_;                       ///< the Start/Stop shortcut ("Ctrl+Alt+L"), or "" for none
    std::vector<Choice> choices_;                 ///< the drop-downs, to refresh
    std::function<void(const std::string&)> go_;  ///< shows another page
};

/// @}

}  // namespace rty::app
