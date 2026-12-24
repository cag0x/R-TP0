#pragma once
/// @file
/// Drawing the subtitle box: word wrap, then GDI+ into a bitmap with per-pixel alpha.
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/core/anchors.h"
#include "rty/core/color.h"

namespace rty::render {

/// @addtogroup core_render
/// @{

/// Style::linger_ms below this: the time follows reading speed, -linger_ms words a minute (issue #278).
constexpr int LINGER_READING = -100;
constexpr int SENTENCES_FIT = 0;  ///< Style::sentences: as many as fit in the height draw() gets

/// How the subtitle looks; the Settings page's [style].
struct Style {
    std::wstring font = L"Segoe UI";  ///< the font family
    int font_size = 28;               ///< points
    int line_spacing = 100;           ///< percent of the font's line height
    int paragraph_spacing = 12;       ///< extra pixels between paragraphs
    int sentences = SENTENCES_FIT;    ///< newest whole sentences kept on screen, or SENTENCES_FIT
    int linger_ms = -225;      ///< with no new text, the oldest sentence goes after this; 0: never; or LINGER_READING
    int unsure_middle = 50;    ///< reading speed: certainty in % where the extra time for unsure words turns
    int unsure_steepness = 8;  ///< reading speed: how suddenly it turns there; 0: a straight line
    color::Rgba text_color{255, 255, 255, 255};   ///< the text's color
    color::Rgba background_color{0, 0, 0, 200};   ///< the box's color, behind the text
    bool text_border = false;                     ///< an outline around the letters
    int text_border_width = 2;                    ///< the outline's width, pixels
    color::Rgba text_border_color{0, 0, 0, 255};  ///< the outline's color
    bool background_border = false;               ///< a frame around the box
    int background_border_width = 2;              ///< the frame's width, pixels
    float scale = 1;  ///< the screen's scaling (1.5 at 150 %): every size above is at 100 %; not a setting
    color::Rgba background_border_color{255, 255, 255, 255};  ///< the frame's color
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
    {"sentences", &Style::sentences, SENTENCES_FIT, 10},
    {"linger_ms", &Style::linger_ms, -300, 60000},  // -300 to -101: reading speed; -100 to -1 aren't used
    {"unsure_middle", &Style::unsure_middle, 10, 90},
    {"unsure_steepness", &Style::unsure_steepness, 0, 20},
    {"text_border_width", &Style::text_border_width, 1, 10},  // PADDING leaves room for 10
    {"background_border_width", &Style::background_border_width, 1, 10},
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
    {"text_border_color", &Style::text_border_color},
    {"background_border_color", &Style::background_border_color},
};

/// A style setting that's on or off: its key and the member it sets.
struct BoolField {
    const char* key;      ///< its name in settings.ini and IPC
    bool Style::* field;  ///< the Style member
};
/// Every on/off style setting, in the Settings page's order.
inline const BoolField BOOL_FIELDS[] = {
    {"text_border", &Style::text_border},
    {"background_border", &Style::background_border},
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
    int box_left = 0;          ///< draw(): the box's left edge; it hugs the text, centered in the width (#54 S5)
    int box_right = 0;         ///< draw(): the box's right edge; the close button sits at its corner
};

/// The color of provisional words (issue #16): the text's color, mixed toward what is behind the letters (the outline,
/// or else the box). Not see-through, so a bright game behind the subtitle can't wash them out. Mixed less, or not
/// at all, where they would be hard to read over a bright or a dark picture (a see-through box). The less sure the
/// words (issue #296), the further toward the faintest that still reads at 4.5:1, in 4 steps so it can't shimmer.
/// @param style The subtitle's style.
/// @param fade 0: sure, the usual shade; 1: not sure at all, the faintest.
/// @return The color, with the text color's alpha.
color::Rgba provisional_color(const Style& style, double fade = 0);

/// Draws the subtitle box at this width; its height fits the text. GDI+ must be started.
/// @param text The text; line breaks start paragraphs.
/// @param width The box's width in pixels.
/// @param style How it looks.
/// @param settled How many of its characters can't change any more; the words after them get provisional_color().
/// @param max_height The most pixels the box may take: the oldest lines go first; 0: no limit. One line always shows.
/// @param fade provisional_color()'s.
/// @return The box; an empty Image if the bitmap can't be made.
Image draw(const std::wstring& text, int width, const Style& style, size_t settled = std::wstring::npos,
           int max_height = 0, double fade = 0);

/// The subtitle box's corners, in pixels at 100 % (#54 SPEC: 6 px on the subtitle and in the preview).
constexpr int BOX_RADIUS = 6;

/// The sample sentence the preview draws.
inline const wchar_t* const PREVIEW_TEXT = L"This is how your subtitles look.";

/// A preview of the subtitle for the Subtitles page (issue #80): the real subtitle, drawn by draw() at a smaller
/// scale, over a soft, out-of-focus scene (#54's mock: a 160° gradient #3b5d7a, #6f8f6a at 55 %, #2f3d2a; not a
/// checkerboard), so its box, outline and see-through show as they will over a game. GDI+ must be started.
/// @param style How the subtitle looks; its scale is multiplied by scale.
/// @param width The preview's width in pixels.
/// @param height Its height in pixels.
/// @param scale How much smaller than on screen (0.6: 60 %).
/// @param text What it says (the first run's Welcome: something said, not a settings sample).
/// @return An opaque image (alpha 255); an empty Image if it can't be made. The box is 80 % of the width, as wide as
/// the real subtitle's box is in its window (greta: the preview must not lie), 18 px above the bottom at 100 %.
Image preview(const Style& style, int width, int height, float scale, const std::wstring& text = PREVIEW_TEXT);

/// A style card's sample (#54's mock): "Hello" in the style's font, colors, outline and frame, at 14 px with a box
/// fitted to it (padding 2 px by 8 px, 4 px corners), centered over a soft 160° gradient (#3b5d7a to #6f8f6a). The
/// outline is a 1.5 px stroke along the letters, drawn straight onto the scene. GDI+ must be started.
/// @param style The style; its size, spacing and widths don't matter, a swatch shows its colors.
/// @param width The sample's width in pixels.
/// @param height Its height in pixels.
/// @return An opaque image; an empty Image if it can't be made.
Image swatch(const Style& style, int width, int height);

/// The buttons on the subtitle (#54, "Buttons on the subtitle"): 32 px squares with 4 px corners, 4 px apart (#77: a
/// hit area of at least 32 px).
constexpr int BUTTON_SIZE = 32;
constexpr int BUTTON_GAP = 4;  ///< between two buttons, and from the box's corner

/// How the buttons on the subtitle look.
struct ButtonsLook {
    color::Rgba icon;                                ///< the icons: the subtitle's text color
    color::Rgba plate;                               ///< behind each button: the box's color, so it reads off the box
    color::Rgba fill;                                ///< over the button under the cursor (Highlight in high contrast;
                                                     ///< transparent otherwise)
    color::Rgba hot_icon;                            ///< its icon (the same as icon, but Highlight's text in contrast)
    color::Rgba line;                                ///< its 2 px line, inside the plate's edge: the text color
    float dim = 0.55f;                               ///< the icons' strength until the cursor is on one (Ada)
    std::wstring icon_font = L"Segoe Fluent Icons";  ///< the icons' family (Segoe MDL2 Assets on Windows 10)
    float scale = 1;                                 ///< the screen's scaling
};

/// Draws a row of icon buttons, left to right, each with its own strength. Transparent around them. GDI+ must be
/// started.
/// @param glyphs The icons, in look.icon_font.
/// @param alpha How strong each button is, 0..1 (its fade in and out): the plate, and the icon at look.dim.
/// @param hot How much each button shows as the one under the cursor, 0..1: its icon in full, fill, line, hot_icon.
/// @param look Its colors and font.
/// @return The row; an empty Image if the bitmap can't be made.
Image draw_buttons(const std::vector<wchar_t>& glyphs, const std::vector<float>& alpha, const std::vector<float>& hot,
                   const ButtonsLook& look);

/// The colors of the move bar: the settings window's, so it reads the same over any game and in any subtitle style.
struct BarColors {
    color::Rgba surface;      ///< the bar
    color::Rgba border;       ///< its edge and the plain button's
    color::Rgba text;         ///< the plain button's text
    color::Rgba muted;        ///< the hint
    color::Rgba accent;       ///< the main button
    color::Rgba accent_text;  ///< its text
};

/// What the move bar says before its buttons (greta: else nobody learns about resizing and Esc).
inline const wchar_t* const MOVE_HINT =
    L"Drag to move, drag the sides to resize. Hold Alt to place it freely. Enter keeps it, Esc cancels.";

/// The bar under the subtitle in move mode (issue #79): a hint (MOVE_HINT), then Done, the main button, and Reset, on a
/// rounded card. GDI+ must be started.
/// @param colors Its colors.
/// @param scale The screen's scaling (1.5 at 150 %).
/// @param done Gets the Done button's rectangle, in the image's pixels.
/// @param reset Gets the Reset button's.
/// @return The bar; an empty Image if the bitmap can't be made.
Image draw_move_bar(const BarColors& colors, float scale, RECT& done, RECT& reset);

/// Draws a dashed frame around the subtitle in move mode, so it reads as movable. GDI+ must be started.
/// @param image The subtitle, as draw() made it.
/// @param color The frame's color.
/// @param scale The screen's scaling.
void draw_move_frame(Image& image, color::Rgba color, float scale);

/// Draws a monitor's anchor lines for a drag: faint white lines with a dark edge, so they show on any picture, and the
/// lines the subtitle is on in a strong color. GDI+ must be started.
/// @param width The monitor's width in pixels.
/// @param height The monitor's height in pixels.
/// @param lines Its lines.
/// @param on_x The vertical line the subtitle is on (a fraction of the width), or a negative number for none.
/// @param on_y The horizontal line it's on, or a negative number for none.
/// @return The picture, transparent between the lines; an empty Image if the bitmap can't be made.
Image draw_anchors(int width, int height, const anchors::Lines& lines, double on_x, double on_y);

/// The message pill's lines: word-wrapped at spaces only (never at a hyphen, so "R-TP0" stays whole), at most
/// max_lines; past that, the last line ends with the words that still fit and "…" (no stop or comma before it).
/// @param text The message.
/// @param max_width The widest a line may be, in pixels.
/// @param max_lines The most lines.
/// @param measure Measures a line.
/// @return The lines, at least one.
std::vector<std::wstring> pill_lines(const std::wstring& text, int max_width, int max_lines, const Measure& measure);

constexpr float PILL_ICON_MIN = 16;  ///< the pill's icon at 100 %: the text's size, but smaller its lines blur

/// How the message pill looks: the app window's colors (Light, Dark, or Windows' high contrast) and fonts.
struct PillLook {
    color::Rgba surface;                             ///< its ground
    color::Rgba border;                              ///< its edge
    color::Rgba text;                                ///< its text
    color::Rgba icon;                                ///< its icon: the accent for info and progress, warn for a warning
    color::Rgba bar;                                 ///< the progress bar
    std::wstring font = L"Segoe UI";                 ///< the text's family
    std::wstring icon_font = L"Segoe Fluent Icons";  ///< the icon's family (Segoe MDL2 Assets on Windows 10)
    float scale = 1;                                 ///< the screen's scaling
    float text_px = 16;  ///< the text's size at 100 %: 14 to 20, as the subtitle's; the rest follows it
};

/// Draws the message pill (SPEC §5): a fully rounded pill with an icon at the left and one line of look.text_px
/// text, cut with "…" to fit, and for progress a 3 px bar along its bottom, inside the round ends. The icon
/// is as big as the text (PILL_ICON_MIN at least), 8 px from it; the sides and height follow the text (at 16 px:
/// 14 px, 36 px tall). Text too long for one line wraps to at most max_lines lines (22 px each, 7 px above and below),
/// only the last one cut with "…"; the pill is as wide as its widest line, the corners keep one line's radius, and the
/// icon sits on the first line. Transparent around it. GDI+ must be started.
/// @param text The message.
/// @param icon The icon's glyph in look.icon_font; 0 for none.
/// @param progress How far, 0..1, for the bar; negative: no bar.
/// @param max_width The widest it may be, in pixels (the subtitle's width, at most 40 times the text's size).
/// @param look Its colors and fonts.
/// @param max_lines The most lines the text may take: 2 for a warning, whose fix comes last; 1 for the rest.
/// @return The pill; an empty Image if the bitmap can't be made.
Image draw_pill(const std::wstring& text, wchar_t icon, float progress, int max_width, const PillLook& look,
                int max_lines = 1);

/// @}

}  // namespace rty::render
