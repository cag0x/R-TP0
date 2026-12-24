#pragma once
/// @file
/// The command dispatcher (issue #281): each module registers its own commands, by name, next to its code; dispatch()
/// runs a command line and applies the rules every command shares, so no module has to repeat them. IPC, the tests and
/// anything else that sends command lines go through it. Pure: tested without a window or the app.
#include <functional>
#include <map>
#include <string>

namespace rty::app::commands {

/// @addtogroup app
/// @{

/// How far the app's start has got, in order. A command names the stage it needs; before it, it isn't run.
enum class Stage {
    Window,   ///< the windows are made: what most commands need
    Plugins,  ///< the plugins are loaded, with their outputs and the pipeline
    Tray,     ///< the tray icon is made: the start is done
};

/// What run() returns for a wrong argument: dispatch() answers `err usage: <usage>`.
inline const std::string USAGE = "\x01usage";

/// One command.
struct Command {
    std::string name;             ///< the first word of the line: "tray"
    std::string usage;            ///< the whole line, for `err usage: ` and `help`: "tray [open|menu [<id>]]"
    std::string help;             ///< what it does, in one line, for `help`
    Stage needs = Stage::Window;  ///< before this stage: `err still starting`
    /// Runs it on the UI thread.
    /// @param arg The rest of the line after the name and one space; "" if there's none.
    /// @return The reply, starting with `ok` or `err `; or USAGE.
    std::function<std::string(const std::string& arg)> run;
};

/// The commands, by name, and the rules they share:
/// - an unknown name: `err unknown command: <name>`
/// - before its stage: `err still starting`; once the app is closing: `err app is closing`
/// - run() returned USAGE: `err usage: <usage>`
///
/// A reply's line breaks are the wire's business: ipc_one_line() (#239). Exceptions are not caught (`crash cpp`).
class Dispatcher {
public:
    /// Adds a command.
    /// @param command The command; its name must be one word.
    /// @return False, and nothing added, if the name is taken, empty, or holds a space: a bug in the caller.
    bool add(Command command);
    /// Says how far the start has got. Stages only go forward: an earlier one is ignored.
    /// @param stage The stage just reached.
    void reached(Stage stage);
    /// The app is closing: every command answers `err app is closing` from now on.
    void closing() { closing_ = true; }
    /// Until every module registers its commands: what runs a line whose name isn't registered (#281, steps 2 to 4).
    /// shortcut: goes with the last module moved (#281, step 5).
    /// @param run Gets the whole line; returns its reply.
    void fallback(std::function<std::string(const std::string& line)> run) { fallback_ = std::move(run); }

    /// Runs one command line.
    /// @param line `<name> [<argument>]`.
    /// @return The reply.
    std::string dispatch(const std::string& line) const;
    /// The `help` command's reply: `ok <usage> | <usage> | ...`, every command sorted by name.
    /// @return The reply.
    std::string help() const;

private:
    std::map<std::string, Command> commands_;                  ///< by name, so help() is sorted
    int stage_ = -1;                                           ///< the stage reached, as an int; -1: none yet
    bool closing_ = false;                                     ///< closing() was called
    std::function<std::string(const std::string&)> fallback_;  ///< fallback()
};

/// @}

}  // namespace rty::app::commands
