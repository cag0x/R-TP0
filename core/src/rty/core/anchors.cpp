/// @file
/// Implementation of rty/core/anchors.h.
/// @ingroup core_render
#include "rty/core/anchors.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace rty::anchors {

namespace {

/// The lines k / count for k = 0..count, and the center.
/// @param count How many parts the size is divided into.
/// @return The fractions, sorted, without repeats.
std::vector<double> fractions(int count) {
    std::vector<double> f{0.5};
    for (int k = 0; k <= count; ++k)
        if (2 * k != count) f.push_back((double)k / count);
    std::sort(f.begin(), f.end());
    return f;
}

/// Where a part of the subtitle is.
/// @param part The part.
/// @param start The subtitle's start.
/// @param length The subtitle's length.
/// @return Its pixel.
int at(Part part, int start, int length) {
    return part == Part::start ? start : part == Part::center ? start + length / 2 : start + length;
}

}  // namespace

Lines lines(int width, int height) {
    int columns = std::max(1, (int)std::lround(5.0 * width / std::max(1, height)));
    return {fractions(columns), fractions(5)};
}

Anchor nearest(int start, int length, int origin, int size, const std::vector<double>& lines, int reach) {
    Anchor best;
    int best_distance = reach + 1;
    for (double line : lines) {
        int p = pixel(line, origin, size);
        for (Part part : {Part::center, Part::start, Part::end}) {  // the center first: it wins a tie
            int delta = p - at(part, start, length);
            if (std::abs(delta) < best_distance) {
                best_distance = std::abs(delta);
                best = {true, line, part, delta};
            }
        }
    }
    return best;
}

int pixel(double line, int origin, int size) { return origin + (int)std::lround(line * size); }

std::string format(double line, int offset) {
    char out[48];
    std::snprintf(out, sizeof out, "%.6f %d", line, offset);
    return out;
}

bool parse(const std::string& text, double& line, int& offset) {
    char* end = nullptr;
    line = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != ' ' || line < 0 || line > 1) return false;
    const char* rest = end + 1;
    long v = std::strtol(rest, &end, 10);
    if (end == rest || *end) return false;
    offset = (int)v;
    return true;
}

}  // namespace rty::anchors
