#pragma once
/// @file
/// The log: levels, loggers tagged by their owners, and the LOG_* macros.
#include <string>

namespace rty::logging {

/// @addtogroup core_system
/// @{

/// How important a line is; set_level() drops the lines below a level.
enum class Level {
    Trace,  ///< per-clip audio and token detail
    Debug,  ///< what the code decided, and why
    Info,   ///< what the user would want to know happened
    Warn,   ///< something went wrong, and the app carries on
    Error,  ///< something failed
    Off,    ///< as a level: log nothing
};

/// How much each line shows: 0 message, 1 + time and level, 2 + [tags], 3 + file:line.
constexpr int MAX_VERBOSITY = 3;

/// Opens the run log, truncating the previous run's.
/// @param path The log file.
/// @return False if it can't be opened.
bool open_file(const std::wstring& path);

/// Sets this module's level: lines below it are dropped before formatting.
/// @param level The level.
void set_level(Level level);
/// This module's level.
/// @return The level.
Level level();
/// Sets how much each line shows.
/// @param verbosity 0..MAX_VERBOSITY; clamped.
void set_verbosity(int verbosity);
/// How much each line shows.
/// @return 0..MAX_VERBOSITY.
int verbosity();

/// Receives every formatted line (ending in '\n'), from whichever thread logged it, while the log lock is held:
/// it must be quick and must not log. nullptr removes it.
using Sink = void (*)(const std::string& line);
/// Sets the sink that gets every line besides the log file.
/// @param sink The sink; nullptr removes it.
void set_sink(Sink sink);

/// A level from its name.
/// @param name "trace", "debug", "info", "warn", "error" or "off".
/// @param out Gets the level.
/// @return False if the name is none of those.
bool level_from_name(const std::string& name, Level& out);
/// A level's name, as level_from_name() reads it.
/// @param level The level.
/// @return Its name.
const char* level_name(Level level);

/// Where a Logger's lines go: the level, verbosity and output of one module (the app, or a plugin DLL).
/// Each DLL links its own copy of this library, whose state is empty, so a plugin must log through loggers derived
/// from the one its Host gives it: those carry the app's backend across the DLL boundary.
struct Backend {
    Level (*level)();                       ///< the module's level()
    int (*verbosity)();                     ///< the module's verbosity()
    void (*emit)(const std::string& line);  ///< writes a formatted line to the module's log
};
/// This module's backend.
/// @return It; valid for the module's lifetime.
const Backend* backend();

/// Tags trace the ownership chain: Logger("ClassB", class_a_logger) prints [ClassB][ClassA].
/// A child also inherits its parent's backend.
class Logger {
public:
    /// A top-level logger, writing to this module's backend.
    /// @param tag Its tag, without brackets.
    explicit Logger(const std::string& tag) : tags_("[" + tag + "]"), backend_(backend()) {}
    /// A logger derived from another, writing to the parent's backend.
    /// @param tag Its tag, without brackets.
    /// @param parent The parent: its tags follow this one's.
    Logger(const std::string& tag, const Logger& parent)
        : tags_("[" + tag + "]" + parent.tags_), backend_(parent.backend_) {}

    /// Whether lines at a level are written.
    /// @param level The level.
    /// @return True if it's at or above the backend's level.
    bool enabled(Level level) const { return level >= backend_->level(); }

    /// Writes a line. Use the LOG_* macros, which fill in file and line and skip formatting below the level.
    /// @param level Its level.
    /// @param file The source file that logs it.
    /// @param line The line in it.
    /// @param fmt A printf format, then its arguments.
    void write(Level level, const char* file, int line, const char* fmt, ...) const
        __attribute__((format(printf, 5, 6)));

    /// Its tags, e.g. "[ClassB][ClassA]".
    /// @return The tags.
    const std::string& tags() const { return tags_; }

private:
    std::string tags_;        ///< its tags, then its parents'
    const Backend* backend_;  ///< where its lines go
};

/// @}

}  // namespace rty::logging

/// @addtogroup core_system
/// @{

/// Logs at a level, formatting only if the logger writes that level.
#define RTY_LOG_AT(logger, lvl, ...)                                                       \
    do {                                                                                   \
        if ((logger).enabled(lvl)) (logger).write((lvl), __FILE__, __LINE__, __VA_ARGS__); \
    } while (0)
/// Logs a printf-style line at Level::Trace.
#define LOG_TRACE(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Trace, __VA_ARGS__)
/// Logs a printf-style line at Level::Debug.
#define LOG_DEBUG(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Debug, __VA_ARGS__)
/// Logs a printf-style line at Level::Info.
#define LOG_INFO(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Info, __VA_ARGS__)
/// Logs a printf-style line at Level::Warn.
#define LOG_WARN(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Warn, __VA_ARGS__)
/// Logs a printf-style line at Level::Error.
#define LOG_ERROR(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Error, __VA_ARGS__)

/// @}
