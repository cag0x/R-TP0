#pragma once
/// @file
/// Colors: 8-bit RGBA, HSV and HSL, and the "#RRGGBBAA" text form.
#include <cstdint>
#include <string>

namespace rty::color {

/// @addtogroup core_render
/// @{

/// An 8-bit RGBA color, straight (not premultiplied) alpha.
struct Rgba {
    uint8_t r = 0;    ///< red
    uint8_t g = 0;    ///< green
    uint8_t b = 0;    ///< blue
    uint8_t a = 255;  ///< alpha: 0 transparent, 255 opaque
    /// Same color and alpha.
    /// @param o The other color.
    /// @return True if every channel matches.
    bool operator==(const Rgba& o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
    /// Not the same color or alpha.
    /// @param o The other color.
    /// @return True if any channel differs.
    bool operator!=(const Rgba& o) const { return !(*this == o); }
};

/// Hue, saturation, value.
struct Hsv {
    double h;  ///< hue, 0..360
    double s;  ///< saturation, 0..1
    double v;  ///< value, 0..1
};
/// Hue, saturation, lightness.
struct Hsl {
    double h;  ///< hue, 0..360
    double s;  ///< saturation, 0..1
    double l;  ///< lightness, 0..1
};

/// RGB to HSV. Hue is 0 for greys, where it has no meaning: callers that edit colors keep their own hue across greys.
/// @param c The color; its alpha is dropped.
/// @return The color in HSV.
Hsv to_hsv(Rgba c);
/// RGB to HSL; hue as in to_hsv(Rgba).
/// @param c The color; its alpha is dropped.
/// @return The color in HSL.
Hsl to_hsl(Rgba c);
/// HSV to RGB.
/// @param hsv The color.
/// @param alpha The alpha to give it.
/// @return The color, rounded to 8 bits.
Rgba from_hsv(Hsv hsv, uint8_t alpha);
/// HSL to RGB.
/// @param hsl The color.
/// @param alpha The alpha to give it.
/// @return The color, rounded to 8 bits.
Rgba from_hsl(Hsl hsl, uint8_t alpha);

/// Exact HSV to HSL, without rounding through 8-bit RGB; the hue passes through unchanged.
/// @param hsv The color.
/// @return The same color in HSL.
Hsl to_hsl(Hsv hsv);
/// Exact HSL to HSV, like to_hsl(Hsv).
/// @param hsl The color.
/// @return The same color in HSV.
Hsv to_hsv(Hsl hsl);

/// How well one color reads on another (WCAG 2): 1 for the same color, up to 21 for black on white. 4.5 is the least
/// for text. Alpha doesn't count.
/// @param a A color.
/// @param b The other one.
/// @return The contrast.
double contrast(Rgba a, Rgba b);

/// Reads "#RRGGBBAA", or "#RRGGBB" for opaque; case-insensitive.
/// @param text The text.
/// @param out Gets the color.
/// @return False if the text isn't one of those forms.
bool parse(const std::string& text, Rgba& out);
/// Writes a color as parse() reads it.
/// @param c The color.
/// @return Always "#RRGGBBAA", upper case.
std::string format(Rgba c);

/// @}

}  // namespace rty::color
