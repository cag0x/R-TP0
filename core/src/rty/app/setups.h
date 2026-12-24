#pragma once
/// @file
/// Ready-made setups (issue #80): Games and videos, VRChat, Meetings and calls, and the user's own. A setup sets only
/// the sound source, which outputs are on, and speech-detection settings; never languages, the model, the theme or
/// shortcuts.
#include <functional>
#include <string>
#include <vector>
#include "rty/app/commands.h"
#include "rty/core/logging.h"
#include "rty/core/presets.h"

namespace rty::app {

/// One setup, as the Home card, the first run and the tray menu show it.
struct Setup {
    std::string id;           ///< "games", "vrchat", "meetings", a file's name, or "custom"
    std::string name;         ///< "Games and videos"
    std::string description;  ///< one line: what it does
};

/// What setups read and change. The app points these at its settings pages and its outputs; tests at fakes.
struct SetupTarget {
    /// A setting's value: page ("input", "listening") and key. False if there's no such setting.
    std::function<bool(const std::string& page, const std::string& key, std::string& value)> get;
    /// Changes a setting as the user would. False and why if the value isn't taken.
    std::function<bool(const std::string& page, const std::string& key, const std::string& value, std::string& why)>
        set;
    /// Whether an output is on; false for one that isn't there.
    std::function<bool(const std::string& output)> output_on;
    /// Turns an output on or off. False if it isn't there or couldn't start.
    std::function<bool(const std::string& output, bool on)> set_output;
};

/// The id of "My own settings": the settings match no setup, or the user set things up by hand.
inline const char* const CUSTOM_SETUP = "custom";

/// Sets where setups apply and reads the user's own setup files (`<dir>\*.ini`, [setup] name and description, then
/// [input] source, [outputs], [listening] and [transcriber] recording); other keys of those sections are logged and
/// left out, other sections are ignored.
/// @param target What setups read and change.
/// @param dirs The folders the user's setup files are in.
/// @param log Where skipped files and keys are reported.
void init_setups(SetupTarget target, const std::vector<std::wstring>& dirs, const logging::Logger& log);

/// Every setup: the built-in ones, the user's files, then "My own settings" (CUSTOM_SETUP).
/// @return The setups, in the order to show them.
std::vector<Setup> setups();

/// Applies a setup: its source, outputs and detection settings, as if the user had set each. CUSTOM_SETUP changes
/// nothing. Values that can't be set (an output that isn't installed) are skipped and named in why.
/// @param id The setup.
/// @param why What couldn't be set, or that there's no such setup.
/// @return True if every value was set.
bool apply_setup(const std::string& id, std::string& why);

/// The setup the current settings match: the first whose every value is in effect, else CUSTOM_SETUP.
/// @return Its id.
std::string current_setup();

/// At start: sets the current setup's values that a restart turns off (Meetings' Saving), so listening does what the
/// setup says. Call once, after init_setups(); a user who turns them off later keeps them off until the next start.
/// @return The values set, as "page key", for the log; empty if none.
std::vector<std::string> resume_setup();

/// The built-in setups as presets (the INI form a user's file has too).
/// @return Them, in the order to show them.
const std::vector<presets::Preset>& builtin_setups();

/// Registers `setups` and `setup` (#281).
/// @param dispatcher Where.
void register_setup_commands(commands::Dispatcher& dispatcher);

}  // namespace rty::app
