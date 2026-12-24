/// @file
/// Implementation of rty/core/color.h.
/// @ingroup core_render
#include "rty/core/color.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace rty::color {

namespace {

/// A color's channels in 0..1, with what HSV and HSL both need.
struct Unit {
    double r;    ///< red, 0..1
    double g;    ///< green, 0..1
    double b;    ///< blue, 0..1
    double max;  ///< the largest channel
    double min;  ///< the smallest channel
    double d;    ///< max - min: the chroma
};

/// A color's channels in 0..1.
/// @param c The color.
/// @return Its channels, their max, min and spread.
Unit unit(Rgba c) {
    Unit u{c.r / 255.0, c.g / 255.0, c.b / 255.0, 0, 0, 0};
    u.max = std::max({u.r, u.g, u.b});
    u.min = std::min({u.r, u.g, u.b});
    u.d = u.max - u.min;
    return u;
}

/// The hue, the same in HSV and HSL.
/// @param u The color.
/// @return 0..360; 0 for greys.
double hue(const Unit& u) {
    if (u.d == 0) return 0;
    double h = u.max == u.r   ? std::fmod((u.g - u.b) / u.d, 6.0)
               : u.max == u.g ? (u.b - u.r) / u.d + 2
                              : (u.r - u.g) / u.d + 4;
    h *= 60;
    return h < 0 ? h + 360 : h;
}

/// A channel in 0..1 as a byte, clamped and rounded.
/// @param x The channel.
/// @return 0..255.
uint8_t to_byte(double x) { return (uint8_t)std::lround(std::clamp(x, 0.0, 1.0) * 255); }

/// Shared tail of HSV and HSL: an RGB color from its chroma, hue and lift.
/// @param c The chroma, 0..1.
/// @param h The hue, in degrees.
/// @param m The offset that lifts every channel, 0..1.
/// @param alpha The alpha.
/// @return The color.
Rgba from_chroma(double c, double h, double m, uint8_t alpha) {
    h = std::fmod(h, 360.0);
    if (h < 0) h += 360;
    double x = c * (1 - std::fabs(std::fmod(h / 60, 2.0) - 1));
    double r = 0, g = 0, b = 0;
    switch ((int)(h / 60)) {
    case 0:
        r = c, g = x;
        break;
    case 1:
        r = x, g = c;
        break;
    case 2:
        g = c, b = x;
        break;
    case 3:
        g = x, b = c;
        break;
    case 4:
        r = x, b = c;
        break;
    default:
        r = c, b = x;
        break;
    }
    return {to_byte(r + m), to_byte(g + m), to_byte(b + m), alpha};
}

}  // namespace

Hsv to_hsv(Rgba c) {
    Unit u = unit(c);
    return {hue(u), u.max == 0 ? 0 : u.d / u.max, u.max};
}

Hsl to_hsl(Rgba c) {
    Unit u = unit(c);
    double l = (u.max + u.min) / 2;
    return {hue(u), u.d == 0 ? 0 : u.d / (1 - std::fabs(2 * l - 1)), l};
}

Rgba from_hsv(Hsv hsv, uint8_t alpha) {
    double c = hsv.v * hsv.s;
    return from_chroma(c, hsv.h, hsv.v - c, alpha);
}

Rgba from_hsl(Hsl hsl, uint8_t alpha) {
    double c = (1 - std::fabs(2 * hsl.l - 1)) * hsl.s;
    return from_chroma(c, hsl.h, hsl.l - c / 2, alpha);
}

Hsl to_hsl(Hsv c) {
    double l = c.v * (1 - c.s / 2);
    double m = std::min(l, 1 - l);
    return {c.h, m == 0 ? 0 : (c.v - l) / m, l};
}

Hsv to_hsv(Hsl c) {
    double v = c.l + c.s * std::min(c.l, 1 - c.l);
    return {c.h, v == 0 ? 0 : 2 * (1 - c.l / v), v};
}

bool parse(const std::string& text, Rgba& out) {
    if ((text.size() != 7 && text.size() != 9) || text[0] != '#') return false;
    for (size_t i = 1; i < text.size(); ++i)
        if (!std::isxdigit((unsigned char)text[i])) return false;  // strtoul alone would take "+", "-" or spaces
    unsigned long v = std::strtoul(text.c_str() + 1, nullptr, 16);
    if (text.size() == 7) v = (v << 8) | 0xFF;
    out = {(uint8_t)(v >> 24), (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v};
    return true;
}

std::string format(Rgba c) {
    char buf[10];
    std::snprintf(buf, sizeof buf, "#%02X%02X%02X%02X", c.r, c.g, c.b, c.a);
    return buf;
}

double contrast(Rgba a, Rgba b) {
    auto light = [](Rgba c) {
        auto part = [](uint8_t v) {
            double x = v / 255.0;
            return x <= 0.04045 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * part(c.r) + 0.7152 * part(c.g) + 0.0722 * part(c.b);
    };
    double x = light(a), y = light(b);
    return (std::max(x, y) + 0.05) / (std::min(x, y) + 0.05);
}

}  // namespace rty::color
