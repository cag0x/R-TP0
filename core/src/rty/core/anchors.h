#pragma once
/// @file
/// Anchors the subtitle snaps to while it's dragged: lines that divide a monitor into fifths, scaled to its aspect.
#include <string>
#include <vector>

namespace rty::anchors {

/// @addtogroup core_render
/// @{

/// The anchor lines of a monitor, as fractions of its width (x) and height (y), sorted, 0 and 1 included.
/// Five rows; round(5 x width / height) columns, so cells stay near square; the center (0.5) is always a line.
struct Lines {
    std::vector<double> x;  ///< vertical lines, fractions of the width
    std::vector<double> y;  ///< horizontal lines, fractions of the height
};

/// The anchor lines of a monitor this size.
/// @param width Its width in pixels.
/// @param height Its height in pixels.
/// @return Its lines.
Lines lines(int width, int height);

/// The part of the subtitle on an anchor line, along one axis.
enum class Part {
    start,   ///< its left or top edge
    center,  ///< its center
    end,     ///< its right or bottom edge
};

/// The subtitle on an anchor line along one axis, or not.
struct Anchor {
    bool set = false;          ///< false: free along this axis
    double line = 0;           ///< the line, a fraction of the monitor's size
    Part part = Part::center;  ///< which of its parts is on the line
    int delta = 0;             ///< pixels to move the subtitle by so the part is on the line
};

/// The nearest line to any of the subtitle's parts (start, center, end) along one axis, within reach.
/// @param start The subtitle's start (left or top), in screen pixels.
/// @param length The subtitle's length (width or height).
/// @param origin The monitor's start, in screen pixels.
/// @param size The monitor's size (width or height).
/// @param lines The lines, fractions of size.
/// @param reach How far, in pixels, a part snaps from; 0: only a part already on a line counts.
/// @return The anchor; not set if no part is within reach.
Anchor nearest(int start, int length, int origin, int size, const std::vector<double>& lines, int reach);

/// Where a line is on screen.
/// @param line The line, a fraction of size.
/// @param origin The monitor's start, in screen pixels.
/// @param size The monitor's size.
/// @return Its pixel.
int pixel(double line, int origin, int size);

/// A place saved against a line: "<line> <offset>", the subtitle's start that many pixels from the line, so it keeps
/// its place on the line when the monitor's size changes. An empty setting means no anchor on that axis.
/// @param line The line, a fraction of the monitor's size.
/// @param offset The subtitle's start minus the line's pixel.
/// @return The text for settings.ini.
std::string format(double line, int offset);

/// Reads text written by format.
/// @param text The text.
/// @param line Gets the line.
/// @param offset Gets the offset.
/// @return False if the text is empty or malformed.
bool parse(const std::string& text, double& line, int& offset);

/// @}

}  // namespace rty::anchors
