#pragma once
#include <cstdint>
#include <string>

namespace rty::color {

struct Rgba {
    uint8_t r = 0, g = 0, b = 0, a = 255;
    bool operator==(const Rgba& o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
    bool operator!=(const Rgba& o) const { return !(*this == o); }
};

struct Hsv {
    double h, s, v;  // h 0..360, s and v 0..1
};
struct Hsl {
    double h, s, l;  // h 0..360, s and l 0..1
};

// Hue is 0 for greys, where it has no meaning: callers that edit colors keep their own hue across greys.
Hsv to_hsv(Rgba c);
Hsl to_hsl(Rgba c);
Rgba from_hsv(Hsv hsv, uint8_t alpha);
Rgba from_hsl(Hsl hsl, uint8_t alpha);

// Exact HSV <-> HSL, without rounding through 8-bit RGB; the hue passes through unchanged.
Hsl to_hsl(Hsv hsv);
Hsv to_hsv(Hsl hsl);

// "#RRGGBBAA", or "#RRGGBB" for opaque; case-insensitive. format() always writes "#RRGGBBAA".
bool parse(const std::string& text, Rgba& out);
std::string format(Rgba c);

}  // namespace rty::color
