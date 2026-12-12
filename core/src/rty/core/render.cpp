/// @file
/// Implementation of rty/core/render.h.
/// @ingroup core_render
#include "rty/core/render.h"
#include <cstdint>
#include <algorithm>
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

Image draw_move_bar(const BarColors& colors, float scale, RECT& done, RECT& reset) {
    auto scaled = [&](int v) { return (int)std::lround(v * scale); };
    const int pad = scaled(8), bw = scaled(96), bh = scaled(32), gap = scaled(8);
    Gdiplus::FontFamily family(L"Segoe UI");
    Gdiplus::Font font(&family, 14.0f * scale, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font small(&family, 12.0f * scale, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    int hint_w = 0;
    {
        HDC screen = GetDC(nullptr);
        Gdiplus::Graphics measure(screen);
        Gdiplus::RectF box;
        measure.MeasureString(MOVE_HINT, -1, &small, Gdiplus::PointF(0, 0), &box);
        hint_w = (int)std::ceil(box.Width);
        ReleaseDC(nullptr, screen);
    }
    const int left = pad + scaled(4) + hint_w + scaled(12);  // the hint, then the buttons
    const int width = left + bw * 2 + gap + pad, height = pad * 2 + bh;
    void* bits = nullptr;
    Image image{make_dib(width, height, &bits), width, height};
    if (!image.bitmap) return {};
    done = {left, pad, left + bw, pad + bh};
    reset = {left + bw + gap, pad, left + bw * 2 + gap, pad + bh};
    Gdiplus::Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)bits);
    Gdiplus::Graphics g(&canvas);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);  // no ClearType on a transparent window
    auto round_rect = [&](const RECT& r, float radius, Gdiplus::Brush& fill, const Gdiplus::Pen* edge) {
        Gdiplus::GraphicsPath path;
        float x = (float)r.left + 0.5f, y = (float)r.top + 0.5f, w = (float)(r.right - r.left) - 1,
              h = (float)(r.bottom - r.top) - 1, d = radius * 2;
        path.AddArc(x, y, d, d, 180, 90);
        path.AddArc(x + w - d, y, d, d, 270, 90);
        path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
        path.AddArc(x, y + h - d, d, d, 90, 90);
        path.CloseFigure();
        g.FillPath(&fill, &path);
        if (edge) g.DrawPath(edge, &path);
    };
    Gdiplus::SolidBrush surface(gdip(colors.surface)), accent(gdip(colors.accent));
    Gdiplus::Pen border(gdip(colors.border), 1);
    round_rect({0, 0, width, height}, (float)scaled(8), surface, &border);
    round_rect(done, (float)scaled(4), accent, nullptr);
    round_rect(reset, (float)scaled(4), surface, &border);
    Gdiplus::StringFormat center;
    center.SetAlignment(Gdiplus::StringAlignmentCenter);
    center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    auto label = [&](const RECT& r, const wchar_t* text, color::Rgba c) {
        Gdiplus::SolidBrush brush(gdip(c));
        Gdiplus::RectF box((float)r.left, (float)r.top, (float)(r.right - r.left), (float)(r.bottom - r.top));
        g.DrawString(text, -1, &font, box, &center, &brush);
    };
    Gdiplus::StringFormat middle;
    middle.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    Gdiplus::SolidBrush muted(gdip(colors.muted));
    g.DrawString(MOVE_HINT, -1, &small, Gdiplus::RectF((float)(pad + scaled(4)), 0, (float)hint_w + 2, (float)height),
                 &middle, &muted);
    label(done, L"Done", colors.accent_text);
    label(reset, L"Reset", colors.text);
    return image;
}

void draw_move_frame(Image& image, color::Rgba color, float scale) {
    DIBSECTION dib;
    if (!image.bitmap || !GetObject(image.bitmap, sizeof dib, &dib)) return;
    Gdiplus::Bitmap canvas(image.width, image.height, image.width * 4, PixelFormat32bppPARGB, (BYTE*)dib.dsBm.bmBits);
    Gdiplus::Graphics g(&canvas);
    float w = 2 * scale;
    Gdiplus::Pen pen(gdip(color), w);
    pen.SetDashStyle(Gdiplus::DashStyleDash);
    g.DrawRectangle(&pen, w / 2, w / 2, (float)image.width - w, (float)image.height - w);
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

/// A new 32-bit top-down DIB section.
/// @param width Its width.
/// @param height Its height.
/// @param pixels Gets its pixels (BGRA).
/// @return It, or nullptr.
static HBITMAP dib(int width, int height, uint32_t*& pixels) {
    BITMAPINFO bi{};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    pixels = (uint32_t*)bits;
    return bmp;
}

Image preview(const Style& style, int width, int height, float scale, const std::wstring& text) {
    Image out;
    uint32_t* px = nullptr;
    if (width <= 0 || height <= 0 || !(out.bitmap = dib(width, height, px))) return {};
    out.width = width;
    out.height = height;
    // The scene: sky #4a6e8c -> #87a7b9 down to the horizon at 60 %, then ground #5d7a4a -> #33452a.
    auto mix = [](uint32_t a, uint32_t b, double t) {
        uint32_t c = 0xff000000;
        for (int sh = 0; sh < 24; sh += 8)
            c |= (uint32_t)(((a >> sh) & 0xff) + (((int)((b >> sh) & 0xff) - (int)((a >> sh) & 0xff)) * t)) << sh;
        return c;
    };
    int horizon = height * 6 / 10;
    for (int y = 0; y < height; ++y) {
        uint32_t c = y < horizon ? mix(0x4a6e8c, 0x87a7b9, (double)y / horizon)
                                 : mix(0x5d7a4a, 0x33452a, (double)(y - horizon) / std::max(1, height - horizon));
        std::fill(px + (size_t)y * width, px + (size_t)(y + 1) * width, c);
    }
    // The subtitle, drawn by the real code, centered near the bottom as on screen.
    Style small = style;
    small.scale = style.scale * scale;
    Image sub = draw(text, width * 8 / 10, small);
    if (sub.bitmap) {
        DIBSECTION ds{};
        GetObject(sub.bitmap, sizeof ds, &ds);
        auto* src = (const uint32_t*)ds.dsBm.bmBits;
        int x0 = (width - sub.width) / 2, y0 = std::max(0, height - sub.height - height / 10);
        for (int y = 0; y < sub.height && y0 + y < height; ++y)
            for (int x = 0; x < sub.width && x0 + x < width; ++x) {
                uint32_t s = src[(size_t)y * sub.width + x], &d = px[(size_t)(y0 + y) * width + x0 + x];
                uint32_t a = s >> 24, c = 0xff000000;
                for (int sh = 0; sh < 24; sh += 8)  // premultiplied: src + dst * (1 - alpha)
                    c |= std::min(255u, ((s >> sh) & 0xff) + ((d >> sh) & 0xff) * (255 - a) / 255) << sh;
                d = c;
            }
        DeleteObject(sub.bitmap);
    }
    return out;
}

}  // namespace rty::render
