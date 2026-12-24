#pragma once
/// @file
/// What a graph's store hands to its drawing: one curve between two times, thinned out for a picture's width.
#include <cstdint>
#include <vector>

namespace rty::graphs {

/// @addtogroup graphs
/// @{

/// What one pixel column shows of a curve. Zoomed in, each value is a point of its own.
struct Point {
    double t;     ///< its first value's time, in seconds of the stream
    float low;    ///< the smallest value in the column, raw: never scaled or in dB
    float high;   ///< the largest; the same as low if there is one value
    bool joined;  ///< a line leads here from the point before; false after a gap and for the first point
};

/// A stretch of time without values.
struct Gap {
    double from;    ///< its start, in seconds of the stream
    double to;      ///< its end
    uint64_t lost;  ///< how many values were lost there; 0: a pause, nothing was sent
};

/// One curve between two times, both lists in the order of time. One point before and one after come along if they
/// exist, so that the line runs to the edges.
struct View {
    std::vector<Point> points;  ///< the values, at most the picture's width + 2
    std::vector<Gap> gaps;      ///< the gaps, at most twice as many; short ones in one column are put together
};

/// @}

}  // namespace rty::graphs
