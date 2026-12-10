#pragma once
#include <string>

namespace rty::logging {

enum class Level { Trace, Debug, Info, Warn, Error, Off };  // trace: per-clip audio and token detail

// How much each line shows: 0 message, 1 + time and level, 2 + [tags], 3 + file:line.
constexpr int MAX_VERBOSITY = 3;

// Opens the run log, truncating the previous run's. Returns false if it can't be opened.
bool open_file(const std::wstring& path);

void set_level(Level level);  // messages below it are dropped before formatting
Level level();
void set_verbosity(int verbosity);  // clamped to 0..MAX_VERBOSITY
int verbosity();

// Receives every formatted line (ending in '\n'), from whichever thread logged it, while the log lock is held:
// it must be quick and must not log. nullptr removes it.
using Sink = void (*)(const std::string& line);
void set_sink(Sink sink);

bool level_from_name(const std::string& name, Level& out);  // "trace" / "debug" / "info" / "warn" / "error" / "off"
const char* level_name(Level level);

// Where a Logger's lines go: the level, verbosity and output of one module (the app, or a plugin DLL).
// Each DLL links its own copy of this library, whose state is empty, so a plugin must log through loggers derived
// from the one its Host gives it: those carry the app's backend across the DLL boundary.
struct Backend {
    Level (*level)();
    int (*verbosity)();
    void (*emit)(const std::string& line);
};
const Backend* backend();  // this module's

// Tags trace the ownership chain: Logger("ClassB", class_a_logger) prints [ClassB][ClassA].
// A child also inherits its parent's backend.
class Logger {
public:
    explicit Logger(const std::string& tag) : tags_("[" + tag + "]"), backend_(backend()) {}
    Logger(const std::string& tag, const Logger& parent)
        : tags_("[" + tag + "]" + parent.tags_), backend_(parent.backend_) {}

    bool enabled(Level level) const { return level >= backend_->level(); }

    // Use the LOG_* macros, which fill in file and line and skip formatting below the level.
    void write(Level level, const char* file, int line, const char* fmt, ...) const
        __attribute__((format(printf, 5, 6)));

    const std::string& tags() const { return tags_; }

private:
    std::string tags_;
    const Backend* backend_;
};

}  // namespace rty::logging

#define RTY_LOG_AT(logger, lvl, ...)                                                       \
    do {                                                                                   \
        if ((logger).enabled(lvl)) (logger).write((lvl), __FILE__, __LINE__, __VA_ARGS__); \
    } while (0)
#define LOG_TRACE(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Trace, __VA_ARGS__)
#define LOG_DEBUG(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Debug, __VA_ARGS__)
#define LOG_INFO(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Info, __VA_ARGS__)
#define LOG_WARN(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Warn, __VA_ARGS__)
#define LOG_ERROR(logger, ...) RTY_LOG_AT(logger, ::rty::logging::Level::Error, __VA_ARGS__)
