/// @file
/// The Plugins page (issue #79): what each plugin adds, outputs switched on and off, the themes plugins bring,
/// where to put new ones, and in its advanced part the files, versions and load errors.
/// @ingroup app
#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/controls.h"
#include "rty/outputs/router.h"
#include "rty/plugins/loader.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// The Plugins page, built with the page kit from the loader's list. Plugins don't come or go while the app runs,
/// so the rows are made once; refresh() follows the outputs' on/off and status.
class PluginsPage {
public:
    /// A theme a plugin brought (a file in its themes folder).
    struct Theme {
        std::string name;    ///< the theme's name, as the Subtitles page lists it
        std::string plugin;  ///< the plugin whose folder it's in
    };
    /// What the page shows and what its controls do.
    struct Setup {
        const plugins::Loader* loader = nullptr;                ///< every plugin found; must outlive the page
        std::vector<Theme> themes;                              ///< themes from plugins' folders
        std::wstring plugins_dir;                               ///< where the user puts plugins (Open plugins folder)
        std::function<bool(const std::string& plugin)> in_use;  ///< an engine or detector the app uses now
        std::function<std::string(const std::string& plugin)> page_of;          ///< its own page's ID, or ""
        std::function<std::wstring(const std::string& plugin)> title_of;        ///< its own page's title, or ""
        std::function<void(const std::string& page)> go;                        ///< shows a settings page, by its ID
        std::function<void(const std::string& output, bool on)> switch_output;  ///< as Where subtitles go does
    };

    /// Makes the page (hidden) and its rows.
    /// @param inst The app's instance.
    /// @param parent The settings window.
    /// @param fonts The window's fonts.
    /// @param palette The theme's colors.
    /// @param setup What it shows.
    PluginsPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, Setup setup);
    PluginsPage(const PluginsPage&) = delete;
    PluginsPage& operator=(const PluginsPage&) = delete;

    /// The page's window.
    /// @return It.
    HWND hwnd() const { return view_.hwnd(); }
    /// Follows a theme change.
    /// @param palette The new colors.
    void set_palette(const Palette& palette) { view_.set_palette(palette); }
    /// The page's rows, for IPC and tests.
    /// @return Page::describe()'s lines.
    std::vector<std::string> describe() const { return view_.describe(); }
    /// The info bar (plugins that didn't load), for IPC and tests: its title, if any, then its text.
    /// @return It, lines separated by "\n"; "" when everything loaded.
    const std::wstring& info_text() const { return info_; }
    /// Shows or hides the advanced part (Details), as its toggle does.
    /// @param on Shown.
    void set_advanced(bool on) { view_.set_advanced(on); }

    /// Follows the outputs (each toggle and Details line from the router's rows) and which engine and detector are in
    /// use.
    /// @param rows Router::rows().
    void refresh(const std::vector<outputs::Router::Row>& rows);
    /// Switches an output as its toggle does, for IPC.
    /// @param output The output plugin's name.
    /// @param on On or off.
    /// @return False if the page has no toggle for it.
    bool toggle(const std::string& output, bool on);
    /// Where a row's › leads: a settings page's ID, or the plugins folder for `folder`.
    /// @param name A plugin's name, `theme:<theme name>` or `folder`.
    /// @return It, or "" if the row leads nowhere.
    std::string target(const std::string& name) const;

    /// A loader error in plain words, for the info bar.
    /// @param plugin The plugin's name (its file name when it didn't load).
    /// @param error The loader's reason.
    /// @return The sentence.
    static std::wstring plain_error(const std::string& plugin, plugins::LoadError error);
    /// The same for a line of the list when several failed: no name, a short reason.
    /// @param error The loader's reason.
    /// @return The reason in plain words.
    static std::wstring plain_reason(plugins::LoadError error);

private:
    /// An output's row: its toggle and its Details row.
    struct OutputRow {
        std::string name;          ///< the plugin's name
        HWND toggle = nullptr;     ///< its on/off
        Page::RowId detail = -1;   ///< its Details row
        std::wstring detail_head;  ///< the Details description before the status
        std::wstring where;        ///< and after it: the DLL, `<folder>\\<file>`
    };

    Setup setup_;                     ///< what it shows
    Page view_;                       ///< the page
    std::vector<OutputRow> outputs_;  ///< the outputs' rows
    /// The rows that say In use / Not in use (engines, the voice model): the plugin's name and that text.
    std::vector<std::pair<std::string, HWND>> usage_;
    /// Sets each usage_ text from Setup::in_use.
    void show_usage();
    std::wstring info_;  ///< the info bar's title and text, for info_text()
};

/// @}

}  // namespace rty::app
