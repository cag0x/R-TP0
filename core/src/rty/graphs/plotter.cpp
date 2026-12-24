#include "rty/graphs/plotter.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace rty::graphs {

using color::Rgba;
using Kind = Shape::Kind;    ///< short for the shapes' kinds
using Align = Shape::Align;  ///< short for the texts' alignments

static const float TEXT = 11;          ///< the texts' height at 100 %
static const double TIME_APART = 62;   ///< the least distance between two vertical lines at 100 %
static const double VALUE_APART = 22;  ///< the same for horizontal ones
static const float LETTER = 0.6f;      ///< a letter's width in a font of fixed width, by its height; a bit too wide

Colors colors(bool dark) {
    if (dark)
        return {{43, 43, 43},   {255, 255, 255}, {197, 197, 197}, {58, 58, 58},
                {51, 140, 237}, {231, 102, 36},  {0, 168, 136}};
    return {{255, 255, 255}, {26, 26, 26},   {95, 95, 95}, {231, 231, 231},
            {37, 125, 224},  {232, 100, 31}, {0, 158, 127}};
}

/// The color for an ink.
/// @param c The graph's colors.
/// @param i The ink.
/// @return The color.
static Rgba ink(const Colors& c, Ink i) {
    switch (i) {
    case Ink::Saved:
        return c.saved;
    case Ink::Trial:
        return c.trial;
    case Ink::Own:
        return c.own;
    case Ink::Muted:
        break;
    }
    return c.muted;
}

/// A color, more transparent.
/// @param c The color.
/// @param alpha 0 to 1.
/// @return It with that part of its alpha.
static Rgba faded(Rgba c, double alpha) {
    c.a = (uint8_t)std::lround(c.a * alpha);
    return c;
}

/// Whether a range can be divided into pixels.
/// @param from Its start.
/// @param to Its end.
/// @return False if it is empty, turned around, endless or not a number.
static bool valid(double from, double to) {
    return std::isfinite(from) && std::isfinite(to) && std::isfinite(to - from) && from < to;
}

/// The multiples of 1, 2 or 5 times a power of ten in a range, at least `apart` pixels from each other.
struct Ticks {
    double step = 0;         ///< the distance between two; 0 if there are none
    std::vector<double> at;  ///< the multiples
    /// Finds them.
    /// @param from The range's start.
    /// @param to Its end.
    /// @param pixels How long the range is on the screen.
    /// @param apart The least distance, in pixels.
    Ticks(double from, double to, double pixels, double apart) {
        if (!valid(from, to) || !(pixels > 0)) return;
        double least = (to - from) / pixels * apart, ten = std::pow(10, std::floor(std::log10(least)));
        if (!(ten > 0)) return;
        for (double m : {1, 2, 5, 10})
            if ((step = m * ten) >= least * (1 - 1e-9)) break;
        double first = std::ceil(from / step - 1e-6);
        for (int i = 0; (first + i) * step <= to + step * 1e-6; ++i) {
            if (first + i + 1 == first + i) break;  // too far from 0 to tell two lines apart
            at.push_back((first + i) * step);
        }
    }
    /// A tick's number, with as many decimals as the step needs.
    /// @param value The tick.
    /// @return Its text.
    std::string number(double value) const {
        int decimals = std::clamp((int)-std::floor(std::log10(step) + 1e-9), 0, 9);
        if (std::fabs(value) < step / 2) value = 0;  // never "-0"
        char text[400];
        std::snprintf(text, sizeof text, "%.*f", decimals, std::fabs(value));
        return (value < 0 ? "\xE2\x88\x92" : "") + std::string(text);  // the minus sign, as wide as a digit
    }
};

/// How wide a text is, estimated.
/// @param text The text.
/// @param height Its height.
/// @return Its width, rather too large than too small.
static float width_of(const std::string& text, float height) {
    auto letters = std::count_if(text.begin(), text.end(), [](char c) { return (c & 0xC0) != 0x80; });
    return (float)letters * height * LETTER;
}

float y_of(double value, const Scale& scale, const Size& size) {
    if (!std::isfinite(value) || !valid(scale.lo, scale.hi)) return NAN;
    if (scale.db) value = 20 * std::log10(std::fabs(value));  // silence: minus infinity, at the bottom
    value = std::clamp(value, scale.lo, scale.hi);
    return (float)((scale.hi - value) / (scale.hi - scale.lo) * size.height);
}

namespace {

/// The list being made, and what all of its parts need.
struct Canvas {
    double from;             ///< the left edge's time
    double to;               ///< the right edge's
    const Size& size;        ///< the graph's size
    const Colors& colors;    ///< its colors
    double dots;             ///< the time between two dots on a trial's line; 0: none
    std::vector<Shape> out;  ///< the list

    /// A length at the screen's scaling.
    /// @param at_100 The length at 100 %.
    /// @return It in pixels.
    float px(double at_100) const { return (float)(at_100 * size.scale); }
    /// Where a time is.
    /// @param t The time.
    /// @return Pixels from the left.
    float x_of(double t) const { return (float)((t - from) / (to - from) * size.width); }

    /// Adds a rectangle.
    /// @param left Its left edge.
    /// @param top Its top.
    /// @param right Its right edge.
    /// @param bottom Its bottom.
    /// @param color Its color.
    /// @param kind Area or Hatched.
    void area(float left, float top, float right, float bottom, Rgba color, Kind kind = Kind::Area) {
        out.push_back({kind, color, {{left, top}, {right, bottom}}});
    }
    /// Adds a line.
    /// @param points What it goes through.
    /// @param color Its color.
    /// @param width Its width at 100 %.
    /// @param dashed Whether it is dashed.
    void line(std::vector<Pixel> points, Rgba color, double width, bool dashed = false) {
        out.push_back({Kind::Line, color, std::move(points), px(width), dashed});
    }
    /// Adds a text.
    /// @param x Where its start, center or end is.
    /// @param y Its middle line.
    /// @param text The text.
    /// @param color Its color.
    /// @param align What is at x.
    void text(float x, float y, const std::string& text, Rgba color, Align align = Align::Left) {
        out.push_back({Kind::Text, color, {{x, y}}, px(TEXT), false, text, align});
    }
    /// A text on a background of its own, so that it can be read on top of a curve.
    /// @param x Where its start, center or end is.
    /// @param y Its middle line.
    /// @param s The text.
    /// @param align What is at x.
    void label(float x, float y, const std::string& s, Align align = Align::Left) {
        float w = width_of(s, px(TEXT)), left = align == Align::Left ? x : align == Align::Right ? x - w : x - w / 2;
        area(left - px(2), y - px(7), left + w + px(2), y + px(7), faded(colors.back, 0.8));
        text(x, y, s, colors.muted, align);
    }
    /// The middle line of a text, moved so that all of it is inside the graph.
    /// @param y Where it would be.
    /// @return Where it is.
    float inside(float y) const { return std::max(px(8), std::min(y, size.height - px(8))); }
    /// Whether the graph is large enough for any text.
    /// @return True if it is.
    bool room_for_text() const { return size.height >= px(16) && size.width >= px(48); }

    /// Adds the lines behind everything.
    /// @param times The vertical ones.
    /// @param values The horizontal ones.
    /// @param scale The values' range.
    void grid(const Ticks& times, const Ticks& values, const Scale& scale) {
        float thin = std::max(1.f, std::round(px(1)));  // whole pixels, so that it's sharp
        for (double t : times.at) {
            float x = std::floor(x_of(t));
            area(x, 0, x + thin, size.height, colors.grid);
        }
        for (double v : values.at) {
            float y = std::floor((float)((scale.hi - v) / (scale.hi - scale.lo) * size.height));
            area(0, y, size.width, y + thin, colors.grid);
        }
    }

    /// Adds a marked range.
    /// @param r The range.
    /// @param shaded Whether it is shaded behind the curves too, not only a bar.
    void range(const Range& r, bool shaded) {
        double a = std::max(r.from, from), b = std::min(r.to, to);
        if (!(a <= b) || r.to < r.from) return;
        float left = x_of(a), right = std::max(x_of(b), left + px(1));  // a very short one stays visible
        if (shaded) area(left, 0, right, size.height, faded(ink(colors, r.ink), 0.12));
        float bottom = size.height - px(r.ink == Ink::Trial ? 8 : 2);
        area(left, bottom - px(5), right, bottom, ink(colors, r.ink));
    }

    /// Adds a curve's points between two interruptions: a dot, a line or a band.
    /// @param top Where the largest values are.
    /// @param bottom Where the smallest are, one for each in top.
    /// @param curve The curve.
    void stretch(const std::vector<Pixel>& top, const std::vector<Pixel>& bottom, const Curve& curve) {
        if (top.empty()) return;
        Rgba color = ink(colors, curve.ink);
        bool band = false;
        for (size_t i = 0; i < top.size() && !curve.dashed; ++i) band |= bottom[i].y - top[i].y > px(1.5);
        if (top.size() == 1) {
            if (band)
                line({top[0], bottom[0]}, color, 1.5);
            else
                out.push_back({Kind::Dot, color, top, px(4)});
            return;
        }
        if (band) {  // along the top, and back along the bottom
            std::vector<Pixel> corners = top;
            corners.insert(corners.end(), bottom.rbegin(), bottom.rend());
            out.push_back({Kind::Polygon, color, std::move(corners)});
        }
        // Through a band's middle too: where the curve jumps between two single values, the band has no width.
        std::vector<Pixel> middle = top;
        for (size_t i = 0; i < top.size(); ++i) middle[i].y = (top[i].y + bottom[i].y) / 2;
        line(middle, color, 1.5, curve.dashed);
        if (curve.ink != Ink::Trial || curve.dashed || !(dots > 0)) return;
        for (size_t i = 1; i < middle.size(); ++i) {  // at fixed times, so that they move with the curve
            const Pixel &a = middle[i - 1], &b = middle[i];
            double t = from + a.x / size.width * (to - from);
            float x = x_of(std::ceil(t / dots) * dots);
            for (; x < b.x; x += (float)(dots / (to - from) * size.width))
                if (x >= a.x)
                    out.push_back({Kind::Dot, color, {{x, a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x)}}, px(6)});
        }
    }

    /// Adds a curve.
    /// @param c The curve.
    /// @param scale The values' range.
    void curve(const Curve& c, const Scale& scale) {
        if (!c.data) return;
        struct Column {
            double x;  // not a float yet: zoomed in, the next value can be very far outside
            float top, bottom;
        };
        std::vector<Pixel> top, bottom;
        std::optional<Column> before;
        auto end = [&] { stretch(top, bottom, c), top.clear(), bottom.clear(), before.reset(); };
        auto add = [&](const Column& s) {
            top.push_back({(float)s.x, s.top}), bottom.push_back({(float)s.x, s.bottom});
        };
        auto between = [](const Column& a, const Column& b, double x) {
            float part = (float)((x - a.x) / (b.x - a.x));
            return Column{x, a.top + (b.top - a.top) * part, a.bottom + (b.bottom - a.bottom) * part};
        };
        for (const Point& p : c.data->points) {
            if (!p.joined) end();
            float a = y_of(p.low, scale, size), b = y_of(p.high, scale, size);
            if (scale.db && p.low < 0 && p.high > 0) a = b = std::min(a, b);  // sound swings through 0: its peak counts
            Column s{(p.t - from) / (to - from) * size.width, std::min(a, b), std::max(a, b)};
            if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(s.x)) {
                end();
                continue;
            }
            if (before && before->x < 0 && s.x > 0) add(between(*before, s, 0));  // the line is cut at the edges
            if (s.x >= 0 && s.x <= size.width)
                add(s);
            else if (before && before->x < size.width && s.x > size.width)
                add(between(*before, s, size.width));
            before = s;
        }
        end();
    }

    /// Adds the gaps where data was lost.
    /// @param gaps A curve's gaps.
    /// @param text The text inside one, if there is room.
    void lost(const std::vector<Gap>& gaps, const std::string& text) {
        for (const Gap& g : gaps) {
            double a = std::max(g.from, from), b = std::min(g.to, to);
            if (!g.lost || !(a <= b)) continue;
            float left = x_of(a), right = std::max(x_of(b), left + px(2));
            area(left, 0, right, size.height, colors.back);
            area(left, 0, right, size.height, colors.muted, Kind::Hatched);
            if (!text.empty() && room_for_text() && width_of(text, px(TEXT)) + px(8) <= right - left)
                label((left + right) / 2, size.height / 2, text, Align::Center);
        }
    }

    /// Adds an event's flag.
    /// @param e The event.
    /// @param next Where the next one is, or the right edge.
    /// @param numbers Where the numbers at the left end.
    void event(const Event& e, float next, float numbers) {
        float x = x_of(e.t);
        Rgba color = ink(colors, e.ink);
        area(x - px(1), px(5), x + px(1), size.height - px(5), color);
        out.push_back({Kind::Polygon, color, {{x, px(5)}, {x + px(7), px(9)}, {x, px(13)}}});
        if (!e.label.empty() && room_for_text() && x + px(8) >= numbers &&
            x + px(12) + width_of(e.label, px(TEXT)) <= next)
            label(x + px(10), px(9), e.label);
    }

    /// Adds the limit.
    /// @param l The limit.
    /// @param y Where it is.
    void limit(const Limit& l, float y) {
        line({{0, y}, {size.width, y}}, colors.muted, 1.5);
        float x = size.width;
        out.push_back({Kind::Polygon, colors.muted, {{x, y - px(6)}, {x - px(9), y}, {x, y + px(6)}}});
        if (!l.label.empty() && room_for_text())
            label(x - px(14), inside(y < px(30) ? y + px(10) : y - px(9)), l.label, Align::Right);
    }
};

}  // namespace

std::vector<Shape> draw(const Plot& plot, const Size& size, const Colors& colors) {
    if (!(size.width > 0) || !(size.height > 0) || !(size.scale > 0)) return {};
    Canvas c{plot.from, plot.to, size, colors, 0, {}};
    c.area(0, 0, size.width, size.height, colors.back);
    if (!valid(plot.from, plot.to)) return std::move(c.out);

    const Ticks times(plot.from, plot.to, size.width, c.px(TIME_APART));
    const Ticks values(plot.scale.lo, plot.scale.hi, size.height, c.px(VALUE_APART));
    c.dots = times.step / 2;
    c.grid(times, values, plot.scale);
    // Two runs' shadings would mix, and the curves would be hard to see on them.
    bool one_run = std::all_of(plot.ranges.begin(), plot.ranges.end(),
                               [&](const Range& r) { return r.ink == plot.ranges.front().ink; });
    for (auto& r : plot.ranges) c.range(r, one_run);
    for (auto& curve : plot.curves) c.curve(curve, plot.scale);
    const float limit = plot.limit ? y_of(plot.limit->value, plot.scale, size) : NAN;
    for (auto& curve : plot.curves)
        if (curve.data) c.lost(curve.data->gaps, plot.lost);
    float numbers = 0;  // where the topmost one ends: an event's text is as high
    if (!values.at.empty()) numbers = c.px(6) + width_of(values.number(values.at.back()) + " " + plot.unit, c.px(TEXT));
    // shortcut: every event gets its flag, however close; thin them out once a graph sends thousands.
    for (size_t i = 0; i < plot.events.size(); ++i) {
        if (!(plot.events[i].t >= plot.from && plot.events[i].t <= plot.to)) continue;
        c.event(plot.events[i],
                i + 1 < plot.events.size() ? std::min(c.x_of(plot.events[i + 1].t), size.width) : size.width, numbers);
    }
    if (c.room_for_text())
        for (double v : values.at) {
            float y = (float)((plot.scale.hi - v) / (plot.scale.hi - plot.scale.lo) * size.height);
            if (std::fabs(c.inside(y) - limit) < c.px(TEXT / 2)) continue;  // it would lie on the limit's line
            bool top = v == values.at.back() && !plot.unit.empty();
            c.label(c.px(4), c.inside(y), values.number(v) + (top ? " " + plot.unit : ""));
        }
    if (std::isfinite(limit)) c.limit(*plot.limit, limit);
    return std::move(c.out);
}

std::vector<Shape> draw_times(double from, double to, const Size& size, const Colors& colors) {
    if (!(size.width > 0) || !(size.height > 0) || !(size.scale > 0)) return {};
    Canvas c{from, to, size, colors, 0, {}};
    c.area(0, 0, size.width, size.height, colors.back);
    const Ticks times(from, to, size.width, c.px(TIME_APART));
    for (double t : times.at) {
        std::string s = times.number(t) + " s";
        float half = width_of(s, c.px(TEXT)) / 2, x = c.x_of(t);
        if (2 * half > size.width) continue;
        c.text(std::clamp(x, half, size.width - half), size.height / 2, s, colors.muted, Align::Center);
    }
    return std::move(c.out);
}

}  // namespace rty::graphs
