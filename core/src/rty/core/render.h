#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/core/color.h"

namespace rty::render {

struct Style {
    std::wstring font = L"Segoe UI";
    int font_size = 28;          // points
    int line_spacing = 100;      // percent of the font's line height
    int paragraph_spacing = 12;  // extra pixels between paragraphs
    int sentences = 2;           // newest whole sentences kept on screen
    int linger_ms = 3000;        // with no new text, the oldest sentence goes after this; 0: never
    color::Rgba text_color{255, 255, 255, 255};
    color::Rgba background_color{0, 0, 0, 200};
};

// The numeric style settings with their allowed ranges, shared by IPC `get`/`set` and the Settings page.
struct IntField {
    const char* key;
    int Style::* field;
    int min, max;
};
inline const IntField INT_FIELDS[] = {
    {"font_size", &Style::font_size, 8, 144},
    {"line_spacing", &Style::line_spacing, 50, 300},
    {"paragraph_spacing", &Style::paragraph_spacing, 0, 200},
    {"sentences", &Style::sentences, 1, 10},
    {"linger_ms", &Style::linger_ms, 0, 60000},
};

struct ColorField {
    const char* key;
    color::Rgba Style::* field;
};
inline const ColorField COLOR_FIELDS[] = {
    {"text_color", &Style::text_color},
    {"background_color", &Style::background_color},
};

constexpr int PADDING = 12;  // pixels around the text inside the subtitle box

// Splits text into paragraphs at '\n' and word-wraps each to max_width pixels.
// A word wider than max_width gets a line of its own. Runs of spaces collapse to one.
using Measure = std::function<int(const std::wstring&)>;
std::vector<std::vector<std::wstring>> wrap(const std::wstring& text, int max_width, const Measure& measure);

// A 32-bit top-down DIB section with premultiplied alpha, ready for UpdateLayeredWindow. The caller owns bitmap.
struct Image {
    HBITMAP bitmap = nullptr;
    int width = 0, height = 0;
};

// Draws the subtitle box at this width; its height fits the text. GDI+ must be started.
// Returns an empty Image if the bitmap can't be made.
Image draw(const std::wstring& text, int width, const Style& style);

}  // namespace rty::render
