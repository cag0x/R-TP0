#pragma once
/// @file
/// The subtitle's place on the screens: its first place, snapping, and what settings.ini keeps of it. It works on plain
/// numbers and asks no window or screen itself, so its tests need no desktop.
#include <string>
#include <vector>
#include "rty/core/anchors.h"
#include "rty/core/logging.h"
#include "rty/core/settings.h"

namespace rty::place {

/// @addtogroup core_render
/// @{

/// A rectangle in real screen pixels; right and bottom are just outside it.
struct Rect {
    int left = 0;    ///< its left edge
    int top = 0;     ///< its top edge
    int right = 0;   ///< just right of it
    int bottom = 0;  ///< just below it
    /// Its width.
    /// @return It, in pixels.
    int width() const { return right - left; }
    /// Its height.
    /// @return It, in pixels.
    int height() const { return bottom - top; }
};

/// A screen (monitor) as the system reports it.
struct Screen {
    std::string name;      ///< its device name, e.g. `\\.\DISPLAY2`
    Rect area;             ///< all of it
    Rect work;             ///< without the taskbar
    bool primary = false;  ///< the main one
};

/// The main screen.
/// @param screens The screens there are, at least one.
/// @return The primary one; the first if none is marked.
const Screen& primary(const std::vector<Screen>& screens);

/// The screen a rectangle's center is on, or the nearest one.
/// @param screens The screens there are, at least one.
/// @param r The rectangle.
/// @return The screen.
const Screen& screen_of(const std::vector<Screen>& screens, const Rect& r);

/// The subtitle's anchors along both axes.
struct Snap {
    anchors::Anchor x;  ///< on a vertical line
    anchors::Anchor y;  ///< on a horizontal line
};

/// The lines a rectangle is on, or within reach of, on a screen.
/// @param r The subtitle's rectangle.
/// @param screen The screen's rectangle.
/// @param reach How far a part snaps from; 0: only parts on a line.
/// @return Its anchors.
Snap anchors_of(const Rect& r, const Rect& screen, int reach);

/// The subtitle's first place: centered on the main screen, 60 % of its width, its top at 3/4 of its height.
/// @param screens The screens there are, at least one.
/// @param height The subtitle's height before its first text.
/// @return Its rectangle.
Rect first(const std::vector<Screen>& screens, int height);

/// The subtitle's place: [subtitle] x, y (its top left) and width, saved when a move ends. An axis on an anchor line
/// (anchor_x, anchor_y: the line and the offset from it, on the screen named by monitor, else the primary one) is
/// placed from the line, so it keeps its place when the resolution or screen changes. A saved place on no screen now
/// (one was unplugged, or the layout changed) falls back to first().
/// @param settings The settings file.
/// @param screens The screens there are, at least one.
/// @param min_width The subtitle's narrowest; a saved place under it falls back too.
/// @param height The subtitle's height before its first text.
/// @param log Where a place off every screen is logged.
/// @return Its rectangle.
Rect load(const settings::Store& settings, const std::vector<Screen>& screens, int min_width, int height,
          const logging::Logger& log);

/// Saves the subtitle's place to [subtitle].
/// @param settings The settings file.
/// @param screens The screens there are, at least one.
/// @param r The subtitle's rectangle.
/// @param log Where the place is logged.
void save(settings::Store& settings, const std::vector<Screen>& screens, const Rect& r, const logging::Logger& log);

/// A place saved before the app was DPI aware (issue #77) is in pixels at 100 % (Windows scaled the app): scales it
/// once to real pixels, so the subtitle doesn't jump after the update.
/// @param settings The settings, [subtitle].
/// @param scale The scaling, 1.5 for 150 %.
/// @param log Where the change is logged.
void migrate(settings::Store& settings, double scale, const logging::Logger& log);

/// @}

}  // namespace rty::place
