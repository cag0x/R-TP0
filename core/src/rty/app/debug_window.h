#pragma once
/// @file
/// The debug window: what's for developers (the Log), only when the app was started with `--debug`.
#include <windows.h>
#include <mutex>
#include <string>
#include "rty/app/shell.h"
#include "rty/core/logging.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// The window "R-TP0 debug", opened from the tray menu: the shell's navigation with one page, Log. Closing it only
/// hides it. One instance: it is the logger's sink while it exists.
class DebugWindow {
public:
    /// Makes the window, hidden, and becomes the logger's sink.
    /// @param inst The app's instance.
    /// @param fonts The shell's fonts; must outlive the window.
    /// @param parent The logger this window's own logger derives from.
    DebugWindow(HINSTANCE inst, const Fonts& fonts, const logging::Logger& parent);
    /// Destroys the window; the logger stops sending lines to it.
    ~DebugWindow();
    DebugWindow(const DebugWindow&) = delete;
    DebugWindow& operator=(const DebugWindow&) = delete;

    /// Shows (and brings to the front) or hides the window.
    /// @param visible True to show it.
    void set_visible(bool visible);
    /// Whether the window is shown.
    /// @return True if it is.
    bool visible() const { return IsWindowVisible(wnd_); }
    /// Takes the settings window's theme.
    /// @param p The colors.
    void set_palette(const Palette& p);
    /// Whether the Log page holds a text (tests); flushes the queued lines first.
    /// @param text The text.
    /// @return True if the Log page contains it.
    bool log_contains(const std::string& text);
    /// The window, for screenshots.
    /// @return The window.
    HWND hwnd() const { return wnd_; }

private:
    /// The window's procedure; forwards to handle().
    /// @wndproc
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static void sink(const std::string& line);
    /// The window's messages.
    /// @winmsg
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);
    void flush_log();
    /// Fits the navigation and the Log page to the window's size.
    void layout();

    logging::Logger log_;        ///< this window's logger
    const Fonts& fonts_;         ///< the shell's fonts
    Palette palette_;            ///< the colors
    HWND wnd_ = nullptr;         ///< the window
    HWND nav_ = nullptr;         ///< the navigation list
    HWND log_edit_ = nullptr;    ///< the Log page's text
    HFONT mono_font_ = nullptr;  ///< the log's font
    HBRUSH bg_brush_ = nullptr;  ///< the palette's bg
    std::mutex pending_mutex_;   ///< guards pending_
    std::string pending_;        ///< log lines not yet on the page
};

/// @}

}  // namespace rty::app
