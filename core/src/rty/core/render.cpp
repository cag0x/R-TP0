/// @file
/// Implementation of rty/core/render.h.
/// @ingroup core_render
#include "rty/core/render.h"
#include <cstdint>
#include <algorithm>
#include <objidl.h>  // gdiplus.h needs IStream, which WIN32_LEAN_AND_MEAN leaves out
#include <gdiplus.h>
#include <cmath>
#include <cwctype>
#include <sstream>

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

constexpr int PROVISIONAL_PERCENT = 35;       ///< how far provisional words are mixed toward the box behind them
constexpr int PROVISIONAL_OUTLINED = 25;      ///< the same with an outline: darker letters look muddy inside it (Ada)
constexpr double PROVISIONAL_CONTRAST = 4.5;  ///< the least they keep to what is behind them (WCAG, AA)

/// Whether a line runs right to left: its first letter with a direction is Hebrew or Arabic.
/// @param line The line.
/// @return True for Hebrew or Arabic.
bool right_to_left(const std::wstring& line) {
    for (wchar_t c : line) {
        if ((c >= 0x0590 && c <= 0x08FF) || (c >= 0xFB1D && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFF)) return true;
        if (std::iswalpha(c)) return false;  // Latin, Cyrillic, CJK...: left to right
    }
    return false;
}

/// A color as GDI+ takes it.
/// @param c The color.
/// @return The same color.
Gdiplus::Color gdip(color::Rgba c) { return Gdiplus::Color(c.a, c.r, c.g, c.b); }

/// A rounded rectangle as a path, for smooth corners (GDI's RoundRect gives jagged ones).
/// @param path Gets the figure.
/// @param r The rectangle.
/// @param radius The corners' radius; 0 for square ones.
void rounded(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& r, float radius) {
    float d = std::min(radius * 2, std::min(r.Width, r.Height));
    if (d <= 0) {
        path.AddRectangle(r);
        return;
    }
    path.AddArc(r.X, r.Y, d, d, 180, 90);
    path.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
    path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
    path.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
    path.CloseFigure();
}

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

color::Rgba provisional_color(const Style& style, double fade) {
    const color::Rgba text = style.text_color;
    const color::Rgba back = style.text_border ? style.text_border_color : style.background_color;
    auto mix = [](color::Rgba from, color::Rgba to, int part, int whole) {
        auto channel = [&](int x, int y) { return (uint8_t)((x * (whole - part) + y * part) / whole); };
        return color::Rgba{channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b), from.a};
    };
    // What the eye sees behind the letters, over the brightest and the darkest picture: the box may be see-through.
    const color::Rgba bright = mix({255, 255, 255, 255}, back, back.a, 255),
                      dark = mix({0, 0, 0, 255}, back, back.a, 255);
    auto reads = [&](int percent) {
        color::Rgba c = mix(text, back, percent, 100);
        return std::min(color::contrast(c, bright), color::contrast(c, dark)) >= PROVISIONAL_CONTRAST;
    };
    int usual = style.text_border ? PROVISIONAL_OUTLINED : PROVISIONAL_PERCENT;
    while (usual > 0 && !reads(usual)) usual -= 5;  // hard to read as it is: less pale, or not at all
    int faintest = usual;
    while (usual > 0 && faintest < 95 && reads(faintest + 1)) ++faintest;
    const int step = (int)std::lround(std::clamp(fade, 0.0, 1.0) * 3);  // 4 steps (Ada)
    return mix(text, back, usual + (faintest - usual) * step / 3, 100);
}

Image draw(const std::wstring& text, int width, const Style& style, size_t settled, int max_height, double fade) {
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
    auto exact = [&](const std::wstring& s) {
        Gdiplus::RectF box;
        measure_g.MeasureString(s.c_str(), (INT)s.size(), &f, Gdiplus::PointF(0, 0), &format, &box);
        return box.Width;
    };
    auto measure = [&](const std::wstring& s) { return (int)std::ceil(exact(s)); };
    auto paragraphs = wrap(text, width - 2 * padding, measure);
    int text_height = (int)std::ceil(f.GetHeight(&measure_g));
    int line_step = text_height * style.line_spacing / 100;
    int lines = 0;
    for (auto& p : paragraphs) lines += (int)p.size();
    auto height_now = [&] {
        return 2 * padding + (lines - 1) * line_step + text_height + ((int)paragraphs.size() - 1) * paragraph_spacing;
    };
    auto is_letter = [](wchar_t c) { return c != L' ' && c != L'\n'; };
    ptrdiff_t dropped = 0;  // letters of the lines dropped from the top, to fit max_height
    while (max_height > 0 && lines > 1 && height_now() > max_height) {
        auto& first = paragraphs.front();
        dropped += std::count_if(first.front().begin(), first.front().end(), is_letter);
        first.erase(first.begin());
        --lines;
        if (first.empty()) paragraphs.erase(paragraphs.begin());
    }
    const int height = height_now();

    // The box hugs the text (#54 S5): its longest line and the padding, centered; the width is the most a line takes.
    int longest = 0;
    for (auto& p : paragraphs)
        for (auto& line : p) longest = std::max(longest, measure(line));
    const int box_w = std::min(width, longest + 2 * padding);
    void* bits = nullptr;
    Image image{make_dib(width, height, &bits), width, height, (width - box_w) / 2, (width - box_w) / 2 + box_w};
    if (!image.bitmap) return {};
    {
        // Draws straight into the DIB's pixels, which use the premultiplied format UpdateLayeredWindow wants.
        Gdiplus::Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)bits);
        canvas.SetResolution(dpi, dpi);
        Gdiplus::Graphics g(&canvas);
        // shortcut: plain anti-aliasing, as ClearType can't blend onto a transparent background.
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);  // pixel edges at whole numbers: a 1 px line stays sharp
        const float radius = BOX_RADIUS * style.scale;
        const float bx = (float)image.box_left, bw = (float)box_w;
        {
            Gdiplus::GraphicsPath box;
            rounded(box, Gdiplus::RectF(bx, 0, bw, (float)height), radius);
            Gdiplus::SolidBrush fill(gdip(style.background_color));
            g.FillPath(&fill, &box);
        }
        Gdiplus::SolidBrush brush(gdip(style.text_color)), provisional(gdip(provisional_color(style, fade)));
        // Where the settled words end, counted without spaces: wrap() drops some of those.
        auto settled_left =
            std::count_if(text.begin(), text.begin() + (ptrdiff_t)std::min(settled, text.size()), is_letter) - dropped;
        // Each line is drawn whole and only colored in two parts, or its words would move a little once they're
        // settled.
        struct Line {
            const std::wstring* text;
            Gdiplus::PointF at;
            int pale;  // from here on its words are provisional; in a right-to-left line, up to here
            bool rtl;  // Arabic or Hebrew: its first words are on the right (#284)
        };
        std::vector<Line> lines;
        float y = (float)padding;
        for (auto& para : paragraphs) {
            for (auto& line : para) {
                float x = (width - measure(line)) / 2.0f;
                size_t cut = 0, end = 0;  // the first provisional word, and the end of the settled one before it
                for (; cut < line.size() && (settled_left > 0 || !is_letter(line[cut])); ++cut)
                    if (is_letter(line[cut])) --settled_left, end = cut + 1;
                // In the middle of the space between them: the letters aren't exactly where they're measured.
                const float settled_w = end ? (exact(line.substr(0, end)) + exact(line.substr(0, cut))) / 2 : 0;
                // shortcut: the line's first letter with a direction decides; a word of the other direction inside
                // it (an English name in Arabic) may be colored wrong; Uniscribe could place each run exactly
                const bool rtl = right_to_left(line);
                int from = rtl ? (int)(x + exact(line) - settled_w) : end ? (int)(x + settled_w) : 0;
                lines.push_back({&line, {x, y}, cut < line.size() ? from : rtl ? 0 : width, rtl});
                y += line_step;
            }
            y += paragraph_spacing;
        }
        Gdiplus::FontFamily family;
        f.GetFamily(&family);
        float em = f.GetSize() * dpi / 72;  // points to pixels at the surface's DPI
        auto add = [&](Gdiplus::GraphicsPath& path, const Line& line) {
            path.AddString(line.text->c_str(), (INT)line.text->size(), &family, f.GetStyle(), em, line.at, &format);
        };
        // The outline is a stroke along the letters' path; the letters are filled over it, so it only shows outside.
        if (style.text_border) {
            Gdiplus::GraphicsPath outline;
            for (auto& line : lines) add(outline, line);
            // Half of it is inside the letters; its width is at size 28 and grows with the text (#54 S6).
            Gdiplus::Pen pen(gdip(style.text_border_color),
                             2.0f * (float)style.text_border_width * style.scale * (float)style.font_size / 28.0f);
            pen.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPath(&pen, &outline);
        }
        for (auto& line : lines) {  // one by one: with a small line spacing their letters overlap
            Gdiplus::GraphicsPath letters;
            if (style.text_border) add(letters, line);
            for (bool sure : {true, false}) {
                const bool left = sure != line.rtl;  // the settled part is on the left, unless right to left
                g.SetClip(left ? Gdiplus::Rect(0, 0, line.pale, height)
                               : Gdiplus::Rect(line.pale, 0, width - line.pale, height));
                auto* color = sure ? &brush : &provisional;
                if (style.text_border)
                    g.FillPath(color, &letters);
                else
                    g.DrawString(line.text->c_str(), (INT)line.text->size(), &f, line.at, &format, color);
            }
        }
        g.ResetClip();
        if (style.background_border) {
            float w = (float)scaled(style.background_border_width);
            Gdiplus::Pen pen(gdip(style.background_border_color), w);
            Gdiplus::GraphicsPath frame;  // along the box's edge, inside it
            rounded(frame, Gdiplus::RectF(bx + w / 2, w / 2, bw - w, height - w), std::max(0.0f, radius - w / 2));
            g.DrawPath(&pen, &frame);
        }
    }
    return image;
}

Image draw_buttons(const std::vector<wchar_t>& glyphs, const std::vector<float>& alpha, const std::vector<float>& hot,
                   const ButtonsLook& look) {
    auto px = [&](float v) { return v * look.scale; };
    const int n = (int)glyphs.size(), size = (int)std::lround(px(BUTTON_SIZE)), gap = (int)std::lround(px(BUTTON_GAP));
    const int width = n * size + (n - 1) * gap;
    void* bits = nullptr;
    Image image{n ? make_dib(width, size, &bits) : nullptr, width, size};
    if (!image.bitmap) return {};
    Gdiplus::Bitmap canvas(width, size, width * 4, PixelFormat32bppPARGB, (BYTE*)bits);
    Gdiplus::Graphics g(&canvas);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);  // ClearType needs an opaque ground
    Gdiplus::FontFamily wanted(look.icon_font.c_str());
    Gdiplus::Font font(wanted.IsAvailable() ? look.icon_font.c_str() : L"Segoe MDL2 Assets", px(18),
                       Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::StringFormat center;
    center.SetAlignment(Gdiplus::StringAlignmentCenter);
    center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    // Each color at the button's strength: its alpha scaled, mixed toward the hot color by hot.
    auto at = [](color::Rgba c, float a) { return gdip({c.r, c.g, c.b, (uint8_t)std::lround(c.a * a)}); };
    auto mix = [](color::Rgba a, color::Rgba b, float t) {
        auto m = [t](uint8_t x, uint8_t y) { return (uint8_t)std::lround(x + (y - x) * t); };
        return color::Rgba{m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a)};
    };
    for (int i = 0; i < n; ++i) {
        float a = std::clamp(alpha[i], 0.0f, 1.0f), h = std::clamp(hot[i], 0.0f, 1.0f);
        if (a <= 0) continue;
        Gdiplus::RectF r((float)(i * (size + gap)), 0, (float)size, (float)size);
        Gdiplus::GraphicsPath shape;
        rounded(shape, r, px(4));
        Gdiplus::SolidBrush plate(at(look.plate, a));
        g.FillPath(&plate, &shape);
        if (h > 0) {
            Gdiplus::SolidBrush fill(at(look.fill, a * h));
            g.FillPath(&fill, &shape);
            Gdiplus::GraphicsPath edge;  // inside the plate: over a bright scene it reads as the button's border
            rounded(edge, Gdiplus::RectF(r.X + px(1), r.Y + px(1), r.Width - px(2), r.Height - px(2)), px(3));
            Gdiplus::Pen line(at(look.line, a * h), px(2));
            g.DrawPath(&line, &edge);
        }
        Gdiplus::SolidBrush ink(at(mix(look.icon, look.hot_icon, h), a * (look.dim + (1 - look.dim) * h)));
        wchar_t s[2] = {glyphs[i], 0};
        g.DrawString(s, 1, &font, r, &center, &ink);
    }
    return image;
}

Image swatch(const Style& style, int width, int height) {
    Image out;
    void* bits = nullptr;
    if (width <= 0 || height <= 0 || !(out.bitmap = make_dib(width, height, &bits))) return {};
    auto* px = (uint32_t*)bits;
    out.width = width;
    out.height = height;
    const float s = style.scale;
    Gdiplus::Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)px);
    Gdiplus::Graphics g(&canvas);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
    {  // the scene: CSS linear-gradient(160deg, #3b5d7a, #6f8f6a)
        const double a = 160 * 3.14159265358979 / 180, dx = std::sin(a), dy = -std::cos(a);
        const double half = (std::abs(width * dx) + std::abs(height * dy)) / 2;
        const float cx = width / 2.0f, cy = height / 2.0f;
        Gdiplus::LinearGradientBrush scene(Gdiplus::PointF(cx - (float)(dx * half), cy - (float)(dy * half)),
                                           Gdiplus::PointF(cx + (float)(dx * half), cy + (float)(dy * half)),
                                           Gdiplus::Color(255, 0x3b, 0x5d, 0x7a),
                                           Gdiplus::Color(255, 0x6f, 0x8f, 0x6a));
        scene.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        g.FillRectangle(&scene, 0, 0, width, height);
    }
    Gdiplus::FontFamily picked(style.font.c_str()), fallback(L"Segoe UI");
    Gdiplus::FontFamily& family = picked.GetLastStatus() == Gdiplus::Ok ? picked : fallback;
    const float em = 14 * s;
    Gdiplus::StringFormat format(Gdiplus::StringFormat::GenericTypographic());
    Gdiplus::GraphicsPath text;
    text.AddString(L"Hello", -1, &family, Gdiplus::FontStyleRegular, em, Gdiplus::PointF(0, 0), &format);
    Gdiplus::RectF bounds;
    Gdiplus::Font font(&family, em, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    g.MeasureString(L"Hello", -1, &font, Gdiplus::PointF(0, 0), &format, &bounds);
    const float bw = bounds.Width + 16 * s, bh = font.GetHeight(&g) + 4 * s;  // padding 2 px by 8 px
    const float bx = (width - bw) / 2, by = (height - bh) / 2;
    Gdiplus::GraphicsPath box;
    rounded(box, Gdiplus::RectF(bx, by, bw, bh), 4 * s);
    Gdiplus::SolidBrush fill(gdip(style.background_color));
    g.FillPath(&fill, &box);
    if (style.background_border) {
        Gdiplus::Pen frame(gdip(style.background_border_color), 1 * s);
        g.DrawPath(&frame, &box);
    }
    Gdiplus::Matrix to_box;
    to_box.Translate(bx + 8 * s, by + 2 * s);
    text.Transform(&to_box);
    if (style.text_border) {  // a stroke along the letters, round joins; the letters filled over it
        Gdiplus::Pen pen(gdip(style.text_border_color), 1.5f * s * 2);  // half of it shows outside the letters
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        g.DrawPath(&pen, &text);
    }
    Gdiplus::SolidBrush letters(gdip(style.text_color));
    g.FillPath(&letters, &text);
    return out;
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
        rounded(path,
                Gdiplus::RectF((float)r.left + 0.5f, (float)r.top + 0.5f, (float)(r.right - r.left) - 1,
                               (float)(r.bottom - r.top) - 1),
                radius);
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

std::vector<std::wstring> pill_lines(const std::wstring& text, int max_width, int max_lines, const Measure& measure) {
    std::vector<std::wstring> lines;
    for (auto& paragraph : wrap(text, max_width, measure))
        for (auto& line : paragraph) lines.push_back(line);
    if (lines.empty()) lines.push_back(L"");
    size_t keep = (size_t)std::max(1, max_lines);
    if (lines.size() <= keep) return lines;
    // Too many: the last line takes the words that fit with "…", cut here rather than by GDI+'s trimming, which
    // spreads the words (Ben). Its trailing stop or comma goes, so it never ends "yet.…".
    std::wstring rest = lines[keep - 1];
    for (size_t i = keep; i < lines.size(); ++i) rest += L" " + lines[i];
    lines.resize(keep);
    std::wstring cut, word;
    std::wistringstream words(rest);
    while (words >> word) {
        std::wstring longer = cut.empty() ? word : cut + L" " + word;
        if (!cut.empty() && measure(longer + L"\u2026") > max_width) break;
        cut = longer;  // a first word too wide stays whole; the drawing trims it
    }
    while (!cut.empty() && std::wstring(L" .,;:").find(cut.back()) != std::wstring::npos) cut.pop_back();
    lines.back() = cut + L"\u2026";
    return lines;
}

Image draw_pill(const std::wstring& text, wchar_t icon, float progress, int max_width, const PillLook& look,
                int max_lines) {
    auto px = [&](float v) { return v * look.scale; };
    auto family = [](const std::wstring& name, const wchar_t* fallback) {
        Gdiplus::FontFamily f(name.c_str());
        return f.IsAvailable() ? name : std::wstring(fallback);
    };
    float t = look.text_px;                                      // greta's sizes are at 16 px text; they scale with it
    float icon_px = std::round(px(std::max(PILL_ICON_MIN, t)));  // whole pixels: thin lines stay sharp
    Gdiplus::Font font(family(look.font, L"Segoe UI").c_str(), std::round(px(t)), Gdiplus::FontStyleRegular,
                       Gdiplus::UnitPixel);
    Gdiplus::Font glyph(family(look.icon_font, L"Segoe MDL2 Assets").c_str(), icon_px, Gdiplus::FontStyleRegular,
                        Gdiplus::UnitPixel);
    Gdiplus::StringFormat one_line(Gdiplus::StringFormatFlagsNoWrap);
    one_line.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    one_line.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    // Measured on a 1x1 bitmap: the text's natural width decides the pill's, up to max_width.
    Gdiplus::Bitmap probe(1, 1, PixelFormat32bppPARGB);
    Gdiplus::Graphics measure(&probe);
    auto width_of = [&](const std::wstring& s) {
        Gdiplus::RectF r;
        measure.MeasureString(s.c_str(), -1, &font, Gdiplus::PointF(0, 0), &one_line, &r);
        return r.Width;
    };
    float need = width_of(text);
    float pad = px(t * 14 / 16), icon_w = icon ? icon_px + px(8) : 0;
    int line_height = (int)std::lround(px(t * 36 / 16));  // one line's pill; its round ends' radius is half of it
    int width = std::min(max_width, (int)std::ceil(pad + icon_w + need + pad));
    if (width < line_height) width = std::min(max_width, line_height);
    float text_w = std::max(0.0f, width - pad - icon_w - pad);
    // Two lines (Ada's messages spec): 22 px lines, 7 px above and below; only the last line is cut with "…".
    // Wrapped by render::wrap, at spaces only: GDI+ would also break "R-TP0" at its hyphen (Ben).
    std::vector<std::wstring> lines{text};
    float row = (float)line_height, top = 0;
    int height = line_height;
    if (max_lines > 1 && need > text_w) {
        lines = pill_lines(text, (int)text_w, max_lines,
                           [&](const std::wstring& s) { return (int)std::ceil(width_of(s)); });
        row = px(t * 22 / 16);
        top = px(t * 7 / 16);
        height = std::max(line_height, (int)std::ceil(top + row * (float)lines.size() + top));
        float widest = 0;  // as wide as its widest line (Ada): a short last line leaves no empty band
        for (auto& l : lines) widest = std::max(widest, width_of(l));
        text_w = std::min(text_w, std::ceil(widest) + 1);
        width = std::min(width, (int)std::ceil(pad + icon_w + text_w + pad));
    }
    void* bits = nullptr;
    Image image{make_dib(width, height, &bits), width, height};
    if (!image.bitmap) return {};
    Gdiplus::Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)bits);
    Gdiplus::Graphics g(&canvas);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);  // ClearType needs an opaque ground
    // The corners keep one line's radius, so two lines make a rounded box, not a bigger pill.
    float d = (float)line_height - 1, w = width - 1.0f, h = height - 1.0f;
    Gdiplus::GraphicsPath shape;
    shape.AddArc(0.5f, 0.5f, d, d, 180, 90);
    shape.AddArc(w - d + 0.5f, 0.5f, d, d, 270, 90);
    shape.AddArc(w - d + 0.5f, h - d + 0.5f, d, d, 0, 90);
    shape.AddArc(0.5f, h - d + 0.5f, d, d, 90, 90);
    shape.CloseFigure();
    Gdiplus::SolidBrush ground(gdip(look.surface));
    g.FillPath(&ground, &shape);
    if (progress >= 0) {  // along the bottom, between the round ends so it never pokes out of them
        g.SetClip(&shape);
        Gdiplus::SolidBrush bar(gdip(look.bar));
        float r = line_height / 2.0f, run = std::max(0.0f, width - 2 * r);
        g.FillRectangle(&bar, r, height - px(3), run * std::clamp(progress, 0.0f, 1.0f), px(3));
        g.ResetClip();
    }
    Gdiplus::Pen edge(gdip(look.border), 1);
    g.DrawPath(&edge, &shape);
    if (icon) {  // on the first line
        Gdiplus::SolidBrush brush(gdip(look.icon));
        wchar_t s[2] = {icon, 0};
        // Typographic: the normal format adds a margin at the left, so the box cut off the icon's right side.
        Gdiplus::StringFormat whole(Gdiplus::StringFormat::GenericTypographic());
        whole.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        whole.SetAlignment(Gdiplus::StringAlignmentCenter);
        whole.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(s, 1, &glyph, Gdiplus::RectF(pad, top, icon_px, row), &whole, &brush);
    }
    Gdiplus::SolidBrush ink(gdip(look.text));
    float x = pad + icon_w;
    for (size_t i = 0; i < lines.size(); ++i)  // a line each; the last one cut with "…" when the rest joined it
        g.DrawString(lines[i].c_str(), -1, &font, Gdiplus::RectF(x, top + row * (float)i, text_w, row), &one_line,
                     &ink);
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
    void* bits = nullptr;
    if (width <= 0 || height <= 0 || !(out.bitmap = make_dib(width, height, &bits))) return {};
    auto* px = (uint32_t*)bits;
    out.width = width;
    out.height = height;
    {
        // The scene: CSS linear-gradient(160deg, #3b5d7a 0%, #6f8f6a 55%, #2f3d2a 100%), its line through the center,
        // as long as CSS makes it so the corners get the end colors.
        const double a = 160 * 3.14159265358979 / 180, dx = std::sin(a), dy = -std::cos(a);
        const double half = (std::abs(width * dx) + std::abs(height * dy)) / 2;
        const float cx = width / 2.0f, cy = height / 2.0f;
        Gdiplus::Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB, (BYTE*)px);
        Gdiplus::Graphics g(&canvas);
        Gdiplus::LinearGradientBrush brush(Gdiplus::PointF(cx - (float)(dx * half), cy - (float)(dy * half)),
                                           Gdiplus::PointF(cx + (float)(dx * half), cy + (float)(dy * half)),
                                           Gdiplus::Color(255, 0x3b, 0x5d, 0x7a),
                                           Gdiplus::Color(255, 0x2f, 0x3d, 0x2a));
        Gdiplus::Color colors[] = {Gdiplus::Color(255, 0x3b, 0x5d, 0x7a), Gdiplus::Color(255, 0x6f, 0x8f, 0x6a),
                                   Gdiplus::Color(255, 0x2f, 0x3d, 0x2a)};
        Gdiplus::REAL stops[] = {0.0f, 0.55f, 1.0f};
        brush.SetInterpolationColors(colors, stops, 3);
        brush.SetWrapMode(Gdiplus::WrapModeTileFlipXY);  // rounding past the ends: the end colors, not a seam
        g.FillRectangle(&brush, 0, 0, width, height);
    }
    // The subtitle, drawn by the real code, centered near the bottom as on screen.
    Style small = style;
    small.scale = style.scale * scale;
    Image sub = draw(text, width * 8 / 10, small);
    if (sub.bitmap) {
        DIBSECTION ds{};
        GetObject(sub.bitmap, sizeof ds, &ds);
        auto* src = (const uint32_t*)ds.dsBm.bmBits;
        int x0 = (width - sub.width) / 2, y0 = std::max(0, height - sub.height - (int)std::lround(18 * style.scale));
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
