/// @file
/// Implementation of rty/core/logging.h.
/// @ingroup core_system
#include "rty/core/logging.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>

namespace rty::logging {

static std::atomic<Level> g_level{Level::Info};      ///< lines below it are dropped
static std::atomic<int> g_verbosity{MAX_VERBOSITY};  ///< how much each line shows (see MAX_VERBOSITY)
static std::mutex g_mutex;                           ///< guards g_file and keeps whole lines together across threads
static FILE* g_file = nullptr;                       ///< run.log, or nullptr
static Sink g_sink = nullptr;                        ///< the debug window's Log page, or nullptr
/// By Level.
static const char* const NAMES[] = {"trace", "debug", "info", "warn", "error", "off"};

bool open_file(const std::wstring& path) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_file) fclose(g_file);
    g_file = _wfopen(path.c_str(), L"w");
    return g_file != nullptr;
}

void set_sink(Sink sink) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_sink = sink;
}

void set_level(Level level) { g_level = level; }
Level level() { return g_level; }
void set_verbosity(int verbosity) { g_verbosity = std::clamp(verbosity, 0, MAX_VERBOSITY); }
int verbosity() { return g_verbosity; }

bool level_from_name(const std::string& name, Level& out) {
    for (int i = 0; i <= (int)Level::Off; ++i) {
        if (name == NAMES[i]) {
            out = (Level)i;
            return true;
        }
    }
    return false;
}

const char* level_name(Level level) { return NAMES[(int)level]; }

/// Writes a finished line to the file and the sink.
/// @param line The line, with its newline.
static void emit(const std::string& line) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_file) {
        fputs(line.c_str(), g_file);
        fflush(g_file);  // keep the last lines if the app crashes
    }
    if (g_sink) g_sink(line);
}

const Backend* backend() {
    static const Backend b{level, verbosity, emit};
    return &b;
}

void Logger::write(Level level, const char* file, int line, const char* fmt, ...) const {
    char msg[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);  // long messages get truncated
    va_end(ap);

    int v = backend_->verbosity();
    std::string out;
    if (v >= 1) {
        SYSTEMTIME t;
        GetLocalTime(&t);
        char head[32];
        snprintf(head, sizeof head, "%02d:%02d:%02d.%03d %-5s ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds,
                 NAMES[(int)level]);
        out += head;
    }
    if (v >= 2) out += tags_ + " ";
    if (v >= 3) {
        const char* base = strrchr(file, '/');
        out += std::string(base ? base + 1 : file) + ":" + std::to_string(line) + "  ";
    }
    out += msg;
    out += '\n';
    backend_->emit(out);
}

}  // namespace rty::logging
