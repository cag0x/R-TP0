#pragma once
/// @file
/// The app's warnings (issue #79, after #77's message pill): something the user has to fix, kept until it's fixed.
/// One place holds them; the subtitle's pill and Home's info bar both show the current one. Main thread only.
/// @ingroup app
#include <functional>
#include <string>
#include <vector>

namespace rty::app {

/// @addtogroup app
/// @{

/// A problem the user has to fix.
struct Warning {
    std::string id;       ///< what it's about: "listen", "model", "download", "shortcut:<key>"; a newer one replaces it
    std::wstring title;   ///< the problem ("Couldn't download the speech model")
    std::wstring text;    ///< what to do next ("The server didn't answer. Try again later.")
    std::wstring action;  ///< the button that fixes it ("Try again", "Change shortcut"), or "" for none
    std::wstring details;  ///< the technical reason, folded away under Home's "Details", or ""
    /// What the button does; nullptr: Home's own fix for the id (listen again; the Shortcuts page for "shortcut:").
    std::function<void()> act;
};

/// Adds a warning, the newest, so it's current; one with the same id goes (it happened again).
/// @param w The warning.
void set_warning(Warning w);
/// Removes a warning: its problem is fixed. Nothing happens if there's none with that id.
/// @param id Its id.
void clear_warning(const std::string& id);
/// Hides a warning the user closed (Home's ✕) until it happens again (set_warning).
/// @param id Its id.
void dismiss_warning(const std::string& id);
/// The newest warning not fixed, closed on Home or not: the tray's badge stays until it's fixed.
/// @return It, or nullptr; valid until the warnings change.
const Warning* newest_warning();
/// The newest warning neither fixed nor closed.
/// @return It, or nullptr; valid until the warnings change.
const Warning* current_warning();
/// A text without the user's profile folder, for Details and a problem report (Ben): the account's name is often the
/// person's. `%LOCALAPPDATA%` and then `%USERPROFILE%` at the start of a path become those names, any case.
/// @param text The text, e.g. "Couldn't load C:\\Users\\Ann\\AppData\\Local\\R-TP0\\models\\x.bin".
/// @return It, e.g. "Couldn't load %LOCALAPPDATA%\\R-TP0\\models\\x.bin".
std::wstring without_profile(std::wstring text);
/// Whether a warning means R-TP0 can't listen: red on Home's bar and the tray's badge, yellow otherwise (greta).
/// @param id The warning's id.
/// @return True for "listen" and "model".
bool is_error(const std::string& id);
/// Calls @p listener after every change (the pill, the settings window): for listeners that live as long as the app.
/// @param listener What to call.
void on_warnings(std::function<void()> listener);

/// @}

}  // namespace rty::app
