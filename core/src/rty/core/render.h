#pragma once
/// @file
/// Drawing the subtitle box: word wrap, then GDI+ into a bitmap with per-pixel alpha.
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/core/color.h"

namespace rty::render {

/// @addtogroup core_render
/// @{

/// How the subtitle looks; the Settings page's [style].
struct Style {
    std::wstring font = L"Segoe UI";             ///< the font family
    int font_size = 28;                          ///< points
    int line_spacing = 100;                      ///< percent of the font's line height
    int paragraph_spacing = 12;                  ///< extra pixels between paragraphs
    int sentences = 2;                           ///< newest whole sentences kept on screen
    int linger_ms = 3000;                        ///< with no new text, the oldest sentence goes after this; 0: never
    color::Rgba text_color{255, 255, 255, 255};  ///< the text's color
    color::Rgba background_color{0, 0, 0, 200};  ///< the box's color, behind the text
};

/// The numeric style settings with their allowed ranges, shared by IPC `get`/`set` and the Settings page.
struct IntField {
    const char* key;     ///< its name in settings.ini and IPC
    int Style::* field;  ///< the Style member
    int min;             ///< the smallest value allowed
    int max;             ///< the largest value allowed
};
/// Every numeric field of Style.
inline const IntField INT_FIELDS[] = {
    {"font_size", &Style::font_size, 8, 144},
    {"line_spacing", &Style::line_spacing, 50, 300},
    {"paragraph_spacing", &Style::paragraph_spacing, 0, 200},
    {"sentences", &Style::sentences, 1, 10},
    {"linger_ms", &Style::linger_ms, 0, 60000},
};

/// A color setting of Style, shared like IntField.
struct ColorField {
    const char* key;             ///< its name in settings.ini and IPC
    color::Rgba Style::* field;  ///< the Style member
};
/// Every color field of Style.
inline const ColorField COLOR_FIELDS[] = {
    {"text_color", &Style::text_color},
    {"background_color", &Style::background_color},
};

constexpr int PADDING = 12;  ///< pixels around the text inside the subtitle box

/// How wide a line of text is drawn, in pixels.
using Measure = std::function<int(const std::wstring&)>;
/// Splits text into paragraphs at line breaks and word-wraps each to max_width pixels.
/// A word wider than max_width gets a line of its own. Runs of spaces collapse to one.
/// @param text The text.
/// @param max_width The widest a line may be, in pixels.
/// @param measure Measures a line.
/// @return The paragraphs, each a list of lines.
std::vector<std::vector<std::wstring>> wrap(const std::wstring& text, int max_width, const Measure& measure);

/// A 32-bit top-down DIB section with premultiplied alpha, ready for UpdateLayeredWindow. The caller owns bitmap.
struct Image {
    HBITMAP bitmap = nullptr;  ///< the DIB section; nullptr: no image
    int width = 0;             ///< in pixels
    int height = 0;            ///< in pixels
};

/// Draws the subtitle box at this width; its height fits the text. GDI+ must be started.
/// @param text The text; line breaks start paragraphs.
/// @param width The box's width in pixels.
/// @param style How it looks.
/// @return The box; an empty Image if the bitmap can't be made.
Image draw(const std::wstring& text, int width, const Style& style);

/// Where the close button sits in a box this wide: its top-right corner, clear of the 8 px edge that resizes the box
/// in edit mode.
/// @param width The box's width in pixels.
/// @return The button's rectangle, in the box's pixels.
RECT close_button(int width);

/// Draws the close button (an x on a disc) onto a drawn box: the disc in the text color, the x in the background color
/// made opaque, so it reads on any pair of colors the text does. GDI+ must be started.
/// @param image The box, from draw.
/// @param style The colors it was drawn with.
void draw_close_button(Image& image, const Style& style);

/// @}

}  // namespace rty::render
