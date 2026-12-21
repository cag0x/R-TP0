#pragma once
/// @file
/// The plotter: curves, marked ranges, events and a limit over time. It turns data and a size into a list of areas,
/// lines, points and texts, and knows no window, so its tests need no desktop; a thin layer puts the list on the
/// screen.
#include <optional>
#include <string>
#include <vector>
#include "rty/core/color.h"
#include "rty/graphs/view.h"

namespace rty::graphs {

/// @addtogroup graphs
/// @{

/// What a graph is drawn with. In high contrast the caller fills it with the system's colors.
struct Colors {
    color::Rgba back;   ///< the background
    color::Rgba text;   ///< texts that matter
    color::Rgba muted;  ///< numbers, the limit and other helpers
    color::Rgba grid;   ///< the grid
    color::Rgba saved;  ///< curves with the saved settings
    color::Rgba trial;  ///< curves with the settings being tried
    color::Rgba own;    ///< a plugin's own curves
};

/// The colors for the built-in themes.
/// @param dark The dark theme.
/// @return The colors.
Colors colors(bool dark);

/// Which of the colors something is drawn in.
enum class Ink {
    Saved,  ///< Colors::saved
    Trial,  ///< Colors::trial; its lines carry dots and its ranges' bars are higher, to differ without color too
    Own,    ///< Colors::own
    Muted,  ///< Colors::muted
};

/// A place in the graph, in pixels from its top left.
struct Pixel {
    float x;  ///< to the right
    float y;  ///< down
};

/// One thing to draw. A list of them is drawn in its order; what reaches past the graph's edges is cut off there.
struct Shape {
    /// What it is.
    enum class Kind {
        Area,     ///< a filled rectangle: points holds its top left and its bottom right
        Hatched,  ///< the same, in diagonal lines
        Polygon,  ///< a filled polygon with the corners in points
        Line,     ///< a line through points, `size` wide
        Dot,      ///< a filled circle around points[0], `size` across
        Text,     ///< text in a font of fixed width, `size` high; points[0] is on its middle line
    };
    /// Which part of a text is at its point.
    enum class Align {
        Left,    ///< its start
        Center,  ///< its center
        Right,   ///< its end
    };
    Kind kind;                  ///< what it is
    color::Rgba color;          ///< its color, with alpha
    std::vector<Pixel> points;  ///< where it is
    float size = 0;             ///< a line's width, a dot's diameter or a text's height, in pixels
    bool dashed = false;        ///< a line's: dashed
    std::string text = {};      ///< a text's: UTF-8
    Align align = Align::Left;  ///< a text's: what is at its point
};

/// How large a graph is.
struct Size {
    float width;      ///< in pixels
    float height;     ///< in pixels
    float scale = 1;  ///< the screen's scaling, 1.5 for 150 %: texts and lines grow with it
};

/// How raw values are shown.
struct Scale {
    bool db = false;  ///< in decibels: 20 log10 |value|
    double lo = -1;   ///< the value at the bottom, in dB if db is set
    double hi = 1;    ///< the value at the top
};

/// A curve. Several values in one point become a band from the smallest to the largest.
struct Curve {
    const View* data = nullptr;  ///< its values
    Ink ink = Ink::Saved;        ///< its color
    bool dashed = false;         ///< a dashed line, for a threshold; it has no band but goes through the middle
};

/// A marked stretch of time, such as detected speech.
struct Range {
    double from;           ///< its start, in seconds of the stream
    double to;             ///< its end; infinity while it goes on
    Ink ink = Ink::Saved;  ///< its color
};

/// Something that happened at one moment.
struct Event {
    double t;            ///< when, in seconds of the stream
    std::string label;   ///< its text, shown if there is room before the next event
    Ink ink = Ink::Own;  ///< its color
};

/// A setting's value, as a line across the graph with a handle at its right end.
struct Limit {
    double value;       ///< the raw value
    std::string label;  ///< its text
};

/// Everything a plotter shows.
struct Plot {
    double from = 0;             ///< the left edge, in seconds of the stream
    double to = 1;               ///< the right edge
    Scale scale;                 ///< the values' range
    std::string unit;            ///< written after the topmost number, such as dBFS
    std::vector<Range> ranges;   ///< behind the curves; shaded only if all have one color
    std::vector<Curve> curves;   ///< the first is at the back
    std::vector<Event> events;   ///< in the order of time
    std::optional<Limit> limit;  ///< the limit
    std::string lost;            ///< the text in a gap where data was lost, if it fits
};

/// Where a raw value is.
/// @param value The value; one outside the range is at the edge.
/// @param scale The range.
/// @param size The graph's size.
/// @return Pixels from the top, or NaN if the value or the range isn't valid.
float y_of(double value, const Scale& scale, const Size& size);

/// Draws a plot. Values that aren't numbers interrupt the line.
/// @param plot What it shows.
/// @param size Its size.
/// @param colors Its colors.
/// @return What to draw, from back to front; nothing if the size is empty.
std::vector<Shape> draw(const Plot& plot, const Size& size, const Colors& colors);

/// Draws the numbers of the time line that all graphs share, at the same places as draw()'s vertical lines.
/// @param from The left edge, in seconds of the stream.
/// @param to The right edge.
/// @param size The strip's size, as wide as the graphs.
/// @param colors Its colors.
/// @return What to draw, from back to front; nothing if the size is empty.
std::vector<Shape> draw_times(double from, double to, const Size& size, const Colors& colors);

/// @}

}  // namespace rty::graphs
