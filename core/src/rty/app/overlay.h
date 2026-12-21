#pragma once
/// @file
/// The windows that float over everything: a picture with see-through parts, above the game, never activated.
#include <windows.h>
#include <functional>
#include "rty/core/render.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// Sets or clears WS_EX_TRANSPARENT: with it a click goes to the window below, as if this one weren't there.
/// @param w The window.
/// @param through True for click-through.
void set_through(HWND w, bool through);

/// Puts an image with per-pixel transparency on a layered window, which takes its size.
/// @param hwnd The window.
/// @param pos Where its top left goes, in screen pixels.
/// @param image The image.
void show_image(HWND hwnd, POINT pos, const render::Image& image);

/// A window that floats over everything and shows one picture: the message pill, the anchor lines, the move bar, the
/// subtitle's buttons. It's never activated, so a game keeps the keys. It lives as long as the app: the system frees
/// it at the end.
class Overlay {
public:
    /// What sets one apart from another. As it is: no owner, every click goes to the window below.
    struct Options {
        const wchar_t* name = L"STATIC";  ///< its window class, which this makes; STATIC: Windows' own
        const wchar_t* title = L"";       ///< its title, for screen readers
        HWND owner = nullptr;             ///< the window it stays above, and goes with
        bool through = true;              ///< clicks go to the window below, until set_through()
        bool hand = false;                ///< the hand as its cursor
        /// Pressed at this pixel of the picture; true: the release comes here too, wherever it is.
        std::function<bool(int x, int y)> press;
        std::function<void(int x, int y)> release;  ///< released at this pixel of the picture (it may be outside)
    };

    Overlay() = default;
    Overlay(const Overlay&) = delete;
    Overlay& operator=(const Overlay&) = delete;

    /// Makes the window, hidden; nothing if it's there already.
    /// @param options What it's like. One with a press or a release needs a name of its own.
    void open(Options options);
    /// Shows a picture without activating the window.
    /// @param image The picture; the overlay owns it from now on.
    /// @param pos Where its top left goes, in screen pixels.
    /// @param below The window it goes just below; nullptr: on top of everything.
    void show(const render::Image& image, POINT pos, HWND below = nullptr);
    /// Hides it; its picture stays.
    void hide();
    /// Whether it shows.
    /// @return True if so.
    bool visible() const { return hwnd_ && IsWindowVisible(hwnd_); }
    /// Lets clicks through to the window below, or takes them.
    /// @param through True for click-through.
    void set_through(bool through) { app::set_through(hwnd_, through); }
    /// What it shows, or showed last.
    /// @return The picture; no bitmap before the first one.
    const render::Image& picture() const { return picture_; }
    /// Where the picture's top left is.
    /// @return The point, in screen pixels.
    POINT pos() const { return pos_; }
    /// Its window, for its tooltips and screenshots.
    /// @return It; nullptr before open().
    HWND hwnd() const { return hwnd_; }

private:
    /// The window's procedure: calls press and release.
    /// @wndproc
    static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    HWND hwnd_ = nullptr;    ///< the window
    Options options_;        ///< what it's like
    render::Image picture_;  ///< what it shows
    POINT pos_{};            ///< where
};

/// @}

}  // namespace rty::app
