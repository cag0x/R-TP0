#pragma once
/// @file
/// The "Where subtitles go" page: every output, on or off.
#include <windows.h>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "rty/app/controls.h"
#include "rty/core/logging.h"
#include "rty/outputs/router.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// What the page shows for an output: its plain name and what it does (a plugin's Info::display_name and
/// description), and whether it has a page of its own to link to.
struct OutputLabel {
    std::wstring name;         ///< "VRChat chatbox"; "": the output's own name
    std::wstring description;  ///< one plain sentence, or ""
    bool page = false;         ///< it has a settings page: a › opens it
};

/// The "Where subtitles go" page (issue #79, design #54): a row per output with its plain name, what it does, its
/// on/off switch and a › to its settings page; an output that couldn't start says why at the top. Built with the
/// page kit (controls.h); the router does the switching.
class OutputsPage {
public:
    /// Makes the page with the router's outputs as they are now.
    /// @param inst The app's instance.
    /// @param parent The settings window, the page's parent.
    /// @param fonts The shell's fonts; must outlive the page.
    /// @param palette The colors.
    /// @param router The outputs; must outlive the page.
    /// @param labels What to show for each output, by its name; the built-in "on-screen" has its own.
    /// @param open Opens an output's settings page (a ›).
    /// @param parent_log The logger this one derives from.
    OutputsPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, outputs::Router& router,
                std::map<std::string, OutputLabel> labels, std::function<void(const std::string&)> open,
                const logging::Logger& parent_log);
    OutputsPage(const OutputsPage&) = delete;
    OutputsPage& operator=(const OutputsPage&) = delete;

    /// The page's window.
    /// @return The handle.
    HWND hwnd() const { return view_.hwnd(); }
    /// The page's layout, for IPC and tests.
    /// @return Its rows, as Page::describe().
    std::vector<std::string> describe() const { return view_.describe(); }
    /// Follows a theme change.
    /// @param palette The new colors.
    void set_palette(const Palette& palette) { view_.set_palette(palette); }
    /// Shows the router's state again: the switches, and why an output couldn't start.
    void refresh();
    /// For IPC `output`: turns an output on or off as its switch does.
    /// @param name The output's name.
    /// @param on True to turn it on.
    /// @return False if there's no such output.
    bool set(const std::string& name, bool on);

    std::function<void()> on_switched;  ///< after the user turned one on or off (the other pages follow)

private:
    /// An output's row.
    struct Row {
        std::string name;       ///< the output's name
        std::wstring shown;     ///< the name the page shows
        HWND toggle = nullptr;  ///< its switch
    };

    outputs::Router& router_;  ///< the outputs
    logging::Logger log_;      ///< "outputs-page"
    Page view_;                ///< the page
    std::vector<Row> rows_;    ///< in the router's order
    bool syncing_ = false;     ///< true while refresh() sets the switches: not the user's changes
};

/// @}

}  // namespace rty::app
