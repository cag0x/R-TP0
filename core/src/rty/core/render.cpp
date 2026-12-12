/// @file
/// Implementation of rty/core/render.h.
/// @ingroup core_render
#include "rty/core/render.h"
#include <objidl.h>  // gdiplus.h needs IStream, which WIN32_LEAN_AND_MEAN leaves out
#include <gdiplus.h>
#include <cmath>

namespace rty::render {

std::vector<std::vector<std::wstring>> wrap(const std::wstring& text, int max_width, const Measure& measure) {
    std::vector<std::vector<std::wstring>> paragraphs;
    size_t start = 0;
    for (;;) {
        size_t end = text.find(L'\n', start);
        std::wstring para = text.substr(start, end == std::wstring::npos ? std::wstring::npos : end - start);
        std::vector<std::wstring> lines;
        std::wstring line;
        for (size_t i = 0; i < para.size();) {
            size_t j = para.find(L' ', i);
            if (j == std::wstring::npos) j = para.size();
            std::wstring word = para.substr(i, j - i);
            i = j + 1;
            if (word.empty()) continue;
            std::wstring candidate = line.empty() ? word : line + L" " + word;
            if (!line.empty() && measure(candidate) > max_width) {
                lines.push_back(line);
                line = word;
            } else {
                line = candidate;
            }
        }
        lines.push_back(line);
        paragraphs.push_back(lines);
        if (end == std::wstring::npos) return paragraphs;
        start = end + 1;
    }
}

namespace {

/// A color as GDI+ takes it.
/// @param c The color.
/// @return The same color.
Gdiplus::Color gdip(color::Rgba c) { return Gdiplus::Color(c.a, c.r, c.g, c.b); }

/// A DIB section the caller owns, and its pixels.
/// @param width Its width in pixels.
/// @param height Its height in pixels.
/// @param bits Gets its pixels: 32-bit, top-down rows.
/// @return The DIB section, or nullptr.
HBITMAP make_dib(int width, int height, void** bits) {
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height;  // negative: top-down rows
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    return CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, bits, nullptr, 0);
}

}  // namespace

Image draw(const std::wstring& text, int width, const Style& style) {
    Gdiplus::Font font(style.font.c_str(), (Gdiplus::REAL)style.font_size, Gdiplus::FontStyleRegular,
                       Gdiplus::UnitPoint);
    Gdiplus::Font fallback(L"Segoe UI", (Gdiplus::REAL)style.font_size, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::Font& f = font.GetLastStatus() == Gdiplus::Ok ? font : fallback;  // font uninstalled since it was picked
    Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
    format.SetFormatFlags(format.GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);

    // Layout, measured on a scratch surface with the same DPI as the real one: the font's points follow the scaling.
    const float dpi = 96 * style.scale;
    auto scaled = [&](int v) { return (int)std::lround(v * style.scale); };
    const int padding = scaled(PADDING), paragraph_spacing = scaled(style.paragraph_spacing);
    Gdiplus::Bitmap scratch(1, 1, PixelFormat32bppPARGB);
    scratch.SetResolution(dpi, dpi);
    Gdiplus::Graphics measure_g(&scratch);
    auto measure = [&](const std::wstring& s) {
        Gdiplus::RectF box;
        measure_g.MeasureString(s.c_str(), (INT)s.size(), &f, Gdiplus::PointF(0, 0), &format, &box);
        return (int)std::ceil(box.Width);
    };
    auto paragraphs = wrap(text, width - 2 * padding, measure);
    int text_height = (int)std::ceil(f.GetHeight(&measure_g));
    int line_step = text_height * style.line_spacing / 100;
    int lines = 0;
    for (auto& p : paragraphs) lines += (int)p.size();
    int height = 2 * padding + (lines - 1) * line_step + text_height + ((int)paragraphs.size() - 1) * paragraph_spacing;

    void* bits = nullptr;
    Image image{make_dib(width, height, &bits), width, height};
    if (!image.bitmap) return {};
    {
        // Draws straight into the DIB's pixels, which use the premultiplied format UpdateLayeredWindow wants.
        Gdiplus::Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)bits);
        canvas.SetResolution(dpi, dpi);
        Gdiplus::Graphics g(&canvas);
        // shortcut: plain anti-aliasing, as ClearType can't blend onto a transparent background.
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.Clear(gdip(style.background_color));
        Gdiplus::SolidBrush brush(gdip(style.text_color));
        // The outline is a stroke along the letters' path; the letters are filled over it, so it only shows outside.
        Gdiplus::GraphicsPath outline;
        Gdiplus::FontFamily family;
        f.GetFamily(&family);
        float em = f.GetSize() * dpi / 72;  // points to pixels at the surface's DPI
        float y = (float)padding;
        for (auto& para : paragraphs) {
            for (auto& line : para) {
                float x = (width - measure(line)) / 2.0f;
                if (style.text_border)
                    outline.AddString(line.c_str(), (INT)line.size(), &family, f.GetStyle(), em, Gdiplus::PointF(x, y),
                                      &format);
                else
                    g.DrawString(line.c_str(), (INT)line.size(), &f, Gdiplus::PointF(x, y), &format, &brush);
                y += line_step;
            }
            y += paragraph_spacing;
        }
        if (style.text_border) {
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::Pen pen(gdip(style.text_border_color), 2.0f * scaled(style.text_border_width));  // half inside
            pen.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPath(&pen, &outline);
            g.FillPath(&brush, &outline);
        }
        if (style.background_border) {
            float w = (float)scaled(style.background_border_width);
            Gdiplus::Pen pen(gdip(style.background_border_color), w);
            g.SetPixelOffsetMode(
                Gdiplus::PixelOffsetModeHalf);  // pixel edges at whole numbers: the frame fills its pixels
            g.DrawRectangle(&pen, w / 2, w / 2, width - w, height - w);
        }
    }
    return image;
}

RECT close_button(int width, float scale) {
    auto scaled = [&](int v) { return (int)std::lround(v * scale); };
    const int size = scaled(22), inset = scaled(10), top = scaled(4);  // inset: past the 8 px resize edge
    return {width - inset - size, top, width - inset, top + size};
}

void draw_close_button(Image& image, const Style& style, int dx) {
    DIBSECTION dib;
    if (!image.bitmap || !GetObject(image.bitmap, sizeof dib, &dib)) return;
    Gdiplus::Bitmap canvas(image.width, image.height, image.width * 4, PixelFormat32bppPARGB, (BYTE*)dib.dsBm.bmBits);
    Gdiplus::Graphics g(&canvas);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    RECT r = close_button(image.width, style.scale);
    OffsetRect(&r, dx, 0);
    float x = (float)r.left, y = (float)r.top, size = (float)(r.right - r.left), m = size * 0.3f;
    Gdiplus::SolidBrush disc(gdip(style.text_color));
    g.FillEllipse(&disc, x, y, size, size);
    color::Rgba cross = style.background_color;
    cross.a = 255;
    Gdiplus::Pen pen(gdip(cross), 2.5f * style.scale);
    g.DrawLine(&pen, x + m, y + m, x + size - m, y + size - m);
    g.DrawLine(&pen, x + size - m, y + m, x + m, y + size - m);
}

Image draw_anchors(int width, int height, const anchors::Lines& lines, double on_x, double on_y) {
    void* bits = nullptr;
    Image image{make_dib(width, height, &bits), width, height};
    if (!image.bitmap) return {};
    Gdiplus::Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)bits);
    Gdiplus::Graphics g(&canvas);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));
    Gdiplus::Pen light(Gdiplus::Color(90, 255, 255, 255), 1), dark(Gdiplus::Color(90, 0, 0, 0), 1);
    Gdiplus::Pen strong(Gdiplus::Color(230, 255, 200, 60), 3);
    auto line = [&](bool vertical, double f, bool on) {
        int p = (int)std::lround(f * ((vertical ? width : height) - 1));  // 1: the far edge's line stays on screen
        auto draw = [&](Gdiplus::Pen& pen, int q) {
            vertical ? g.DrawLine(&pen, q, 0, q, height) : g.DrawLine(&pen, 0, q, width, q);
        };
        if (on) return draw(strong, p);
        draw(dark, p + 1);
        draw(light, p);
    };
    for (double f : lines.x) line(true, f, false);
    for (double f : lines.y) line(false, f, false);
    if (on_x >= 0) line(true, on_x, true);
    if (on_y >= 0) line(false, on_y, true);
    return image;
}

}  // namespace rty::render
