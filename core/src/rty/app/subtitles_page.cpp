/// @file
/// Implementation of rty/app/subtitles_page.h.
/// @ingroup app
#include "rty/app/subtitles_page.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <commctrl.h>
#include <objidl.h>  // before gdiplus.h: it needs PROPID
#include <gdiplus.h>
#include "rty/app/color_picker.h"
#include "rty/app/page_ids.h"
#include "rty/app/settings_window.h"
#include "rty/core/lang.h"
#include "rty/core/presets.h"
#include "rty/core/utf8.h"
#include "rty/outputs/subtitle_text.h"

namespace rty::app {

/// The Theme choice that follows Windows' light or dark mode.
static const wchar_t FOLLOW_WINDOWS[] = L"Follow Windows";
/// "How long a sentence stays": reading speeds (-words a minute), then times in ms; 0 is "Never" (issue #278).
static const int LINGER_STEPS[] = {-150, -225, -300, 1000, 2000, 3000, 5000, 10000, 30000, 60000, 0};
/// "Sentences on screen": as many as fit, then 1-5 (greta: more covers the game).
static const int LINE_STEPS[] = {render::SENTENCES_FIT, 1, 2, 3, 4, 5};

/// EnumFontFamiliesExW's callback: collects the font names, without the vertical ('@') variants.
/// @param lf The font.
/// @param tm Its metrics, unused.
/// @param type Its type, unused.
/// @param fonts The std::set<std::wstring> to add to.
/// @return 1, to go on.
static int CALLBACK add_font(const LOGFONTW* lf, const TEXTMETRICW* tm, DWORD type, LPARAM fonts) {
    (void)tm;
    (void)type;
    if (lf->lfFaceName[0] != L'@') ((std::set<std::wstring>*)fonts)->insert(lf->lfFaceName);
    return 1;
}

/// A time step in words: "3 seconds", "1 minute", "Never".
/// @param ms The time.
/// @return The words.
static std::wstring time_words(int ms) {
    if (ms == -150) return lang::text("subtitles.reading_slow");
    if (ms == -225) return lang::text("subtitles.reading_normal");
    if (ms == -300) return lang::text("subtitles.reading_fast");
    if (ms < render::LINGER_READING) return lang::text("subtitles.reading_other", {{"wpm", (long long)-ms}});
    if (ms <= 0) return L"Never";
    if (ms % 60000 == 0) return std::to_wstring(ms / 60000) + (ms == 60000 ? L" minute" : L" minutes");
    wchar_t s[32];
    if (ms % 1000)
        swprintf(s, 32, L"%.1f seconds", ms / 1000.0);
    else
        swprintf(s, 32, ms == 1000 ? L"%d second" : L"%d seconds", ms / 1000);
    return s;
}

/// The box color's alpha as "see-through": 0 % for an opaque box, 100 % for none.
/// @param alpha The alpha, 0-255.
/// @return The percentage.
static int see_through(uint8_t alpha) { return (int)std::lround((255 - alpha) * 100 / 255.0); }

/// How long a sentence of 10 words stays at a certainty, as the example under the curve says.
/// @param style The style: its reading speed and curve.
/// @param certainty 0 to 1.
/// @return The time, as "2.7 s".
static std::wstring example_time(const render::Style& style, double certainty) {
    double s = 10 * 60.0 / -style.linger_ms *
               outputs::unsure_stretch(certainty, style.unsure_middle / 100.0, style.unsure_steepness);
    s = std::clamp(s, outputs::READING_SHORTEST_MS / 1000.0, outputs::READING_LONGEST_MS / 1000.0);
    return lang::text("subtitles.seconds", {{"seconds", s, std::fabs(s - std::round(s)) < 0.05 ? 0 : 1}});
}

/// The curve's name for screen readers: the curve in words.
/// @param style The style.
/// @return The name.
static std::wstring curve_name(const render::Style& style) {
    auto at = [&](double c) {
        return lang::Value("at" + std::to_string((int)(c * 100)),
                           outputs::unsure_stretch(c, style.unsure_middle / 100.0, style.unsure_steepness), 1);
    };
    return lang::text("subtitles.curve_name", {at(0.75), at(0.5), at(0.25)});
}

/// Paints "Unsure words stay longer"'s curve (issue #278, Ada's design): how much longer a word stays, 1x to 3x, by
/// how sure the app is, 0% to 100%; a dashed line at the middle point; the example under it.
/// @param dc Where.
/// @param rc Its rectangle.
/// @param pal The page's colors.
/// @param style The style: reading speed and curve.
/// @param scale The screen's scaling.
static void paint_curve(HDC dc, const RECT& rc, const Palette& pal, const render::Style& style, float scale) {
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    auto color = [](COLORREF c, BYTE a = 255) { return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c)); };
    Gdiplus::SolidBrush card(color(pal.surface)), muted(color(pal.muted)), area(color(pal.accent, 31));
    g.FillRectangle(&card, (INT)rc.left, (INT)rc.top, (INT)(rc.right - rc.left), (INT)(rc.bottom - rc.top));
    // Ada's 560 x 150 drawing, at most that wide, after the card's 16 px inside
    const float pad = 16 * scale, u = std::min(scale, (rc.right - rc.left - 2 * pad) / 560.0f);
    const float ox = rc.left + pad, oy = rc.top + 12 * scale;
    auto x = [&](double c) { return ox + (float)(44 + c * 500) * u; };
    auto y = [&](double f) { return oy + (float)(112 - (f - 1) * 48) * u; };
    const double mid = style.unsure_middle / 100.0, k = style.unsure_steepness;
    Gdiplus::Pen grid(color(pal.muted, 77), 1), axis(color(pal.muted), 1), curve(color(pal.accent), 2 * u);
    g.DrawLine(&grid, x(0), y(3), x(1), y(3));
    g.DrawLine(&grid, x(0), y(2), x(1), y(2));
    g.DrawLine(&axis, x(0), y(1), x(1), y(1));
    std::vector<Gdiplus::PointF> points;
    for (int i = 0; i <= 100; ++i) points.push_back({x(i / 100.0), y(outputs::unsure_stretch(i / 100.0, mid, k))});
    Gdiplus::GraphicsPath fill;
    fill.AddLines(points.data(), (INT)points.size());
    fill.AddLine(x(1), y(1), x(0), y(1));
    fill.CloseFigure();
    g.FillPath(&area, &fill);
    curve.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawLines(&curve, points.data(), (INT)points.size());
    Gdiplus::Font small(L"Segoe UI", 12 * u, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::StringFormat right, center, left;
    right.SetAlignment(Gdiplus::StringAlignmentFar);
    center.SetAlignment(Gdiplus::StringAlignmentCenter);
    right.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    auto text = [&](const std::wstring& s, float px, float py, Gdiplus::StringFormat& f) {
        g.DrawString(s.c_str(), (INT)s.size(), &small, Gdiplus::PointF(px, py), &f, &muted);
    };
    text(L"3\u00D7", x(0) - 8 * u, y(3), right);
    text(L"2\u00D7", x(0) - 8 * u, y(2), right);
    text(L"1\u00D7", x(0) - 8 * u, y(1), right);
    text(L"0%", x(0), y(1) + 6 * u, left);
    Gdiplus::StringFormat to_end;
    to_end.SetAlignment(Gdiplus::StringAlignmentFar);
    text(lang::text("subtitles.curve_sure"), x(1), y(1) + 6 * u, to_end);
    if (k > 0) {
        Gdiplus::Pen dashed(color(pal.muted), 1);
        dashed.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&dashed, x(mid), y(3), x(mid), y(1));
        if (style.unsure_middle >= 15 && style.unsure_middle <= 80)
            text(std::to_wstring(style.unsure_middle) + L"%", x(mid), y(1) + 6 * u, center);
    }
    text(lang::text("subtitles.curve_axis"), x(0.5), y(1) + 21 * u, center);
    // the example, wrapped across the width
    const int wpm = -style.linger_ms;
    // shortcut: a reading speed set by hand is named after the nearest of the three; it's only an example
    const char* speed = wpm < 188   ? "subtitles.speed_slow"
                        : wpm < 263 ? "subtitles.speed_normal"
                                    : "subtitles.speed_fast";
    std::wstring example = lang::text("subtitles.example", {{"speed", lang::Text{speed, {}}},
                                                            {"sure", example_time(style, 1)},
                                                            {"mid", example_time(style, 0.75)},
                                                            {"unsure", example_time(style, 0)}});
    Gdiplus::RectF box(ox, oy + 152 * u, rc.right - pad - ox, rc.bottom - (oy + 152 * u));
    g.DrawString(example.c_str(), (INT)example.size(), &small, box, &left, &muted);
}

/// Draws a bitmap into a rectangle with smooth rounded corners (a GDI+ path filled with it; GDI's clipping would
/// give jagged ones), then frees it.
/// @param dc The target.
/// @param rc Where.
/// @param bitmap The picture, as big as rc; nothing is drawn if null.
/// @param radius The corners' radius in pixels.
static void blit(HDC dc, const RECT& rc, HBITMAP bitmap, float radius) {
    if (!bitmap) return;
    {
        Gdiplus::Bitmap picture(bitmap, nullptr);
        Gdiplus::TextureBrush brush(&picture);
        brush.TranslateTransform((float)rc.left, (float)rc.top);
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        float x = (float)rc.left, y = (float)rc.top, w = (float)(rc.right - rc.left), h = (float)(rc.bottom - rc.top);
        float d = std::min(2 * radius, std::min(w, h));
        Gdiplus::GraphicsPath path;
        if (d > 0) {
            path.AddArc(x, y, d, d, 180, 90);
            path.AddArc(x + w - d, y, d, d, 270, 90);
            path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
            path.AddArc(x, y + h - d, d, d, 90, 90);
            path.CloseFigure();
        } else {
            path.AddRectangle(Gdiplus::RectF(x, y, w, h));
        }
        g.FillPath(&brush, &path);
    }
    DeleteObject(bitmap);
}

SubtitlesPage::SubtitlesPage(HINSTANCE inst, SettingsWindow& window, const Fonts& fonts, const Palette& palette,
                             render::Style& style, std::function<void()> on_changed, PluginPage::PickColor pick,
                             const logging::Logger& parent_log)
    : window_(window),
      style_(style),
      changed_(std::move(on_changed)),
      pick_color_(std::move(pick)),
      log_("subtitles-page", parent_log),
      view_(inst, window.hwnd(), fonts, palette) {
    syncing_ = true;
    view_.group(L"");
    auto row = view_.row(L"Theme", L"Colors of this window and of the subtitles");
    view_.set_id(row, "theme");
    theme_ = view_.add_dropdown(row, {}, -1, [this](int i) {
        if (syncing_ || i < 0 || i >= (int)theme_ids_.size()) return;
        window_.set_theme(theme_ids_[(size_t)i]);  // the window calls set_palette() and sync()
    });
    sync_themes();
    // shortcut: a link to its own page until the outputs' group moves here (B3).
    view_.add_link(view_.row(L"Where subtitles go", L"Subtitles on screen and where else they're sent"),
                   [this] { window_.select_page(page_id::OUTPUTS); });

    preview_ = view_.block(150, L"Subtitle preview", [this](HDC dc, const RECT& rc, const Palette& pal) {
        blit(dc, rc, window_.preview(rc.right - rc.left, rc.bottom - rc.top),
             pal.radius * GetDpiForWindow(view_.hwnd()) / 96.0f);
    });

    std::vector<std::wstring> names;
    for (auto& [id, name] : window_.subtitle_styles())
        if (id != "custom") card_ids_.push_back(id), names.push_back(widen(name));
    card_ids_.push_back("custom");
    names.push_back(L"Custom");
    cards_ = view_.add_cards(
        L"Style", names, -1,
        [this](int i, HDC dc, const RECT& rc, const Palette& pal) {  // the style over a slice of the preview's scene
            render::Style s = style_;
            const std::string& id = card_ids_[(size_t)i];
            const presets::Preset* p =
                id == "theme" ? &window_.theme_preset() : presets::find(presets::builtin_styles(), id);
            std::vector<std::string> problems;
            if (id != "custom" && p) presets::apply_style(p->ini, "subtitle", s, problems);
            s.scale = GetDpiForWindow(view_.hwnd()) / 96.0f;
            blit(dc, rc, render::swatch(s, rc.right - rc.left, rc.bottom - rc.top).bitmap,
                 pal.radius * s.scale / 2);  // #54: 4 px samples in 8 px cards
        },
        [this](int i) {
            if (!syncing_ && card_ids_[(size_t)i] != "custom") window_.set_subtitle_style(card_ids_[(size_t)i]);
        });

    view_.group(L"Text");
    row = view_.row(L"Size", L"How big the letters are");
    view_.set_id(row, "font_size");
    details_["font_size"] = {view_.add_slider(
                                 row, 8, 144, style_.font_size, [](int v) { return std::to_wstring(v); },
                                 [this](int v) {
                                     style_.font_size = v;
                                     changed("font_size");
                                 }),
                             "slider"};
    std::set<std::wstring> fonts_found;
    LOGFONTW query{};
    query.lfCharSet = DEFAULT_CHARSET;
    HDC dc = GetDC(nullptr);
    EnumFontFamiliesExW(dc, &query, add_font, (LPARAM)&fonts_found, 0);
    ReleaseDC(nullptr, dc);
    fonts_list_.assign(fonts_found.begin(), fonts_found.end());
    row = view_.row(L"Font", L"");
    view_.set_id(row, "font");
    details_["font"] = {view_.add_dropdown(row, fonts_list_, -1,
                                           [this](int i) {
                                               if (i < 0 || i >= (int)fonts_list_.size()) return;
                                               style_.font = fonts_list_[(size_t)i];
                                               changed("font");
                                           }),
                        "font"};
    auto color_row = [this](const wchar_t* label, const wchar_t* description, const char* key, Page::RowId parent) {
        auto r = view_.row(label, description, parent);
        color::Rgba render::Style::* field = nullptr;
        for (auto& f : render::COLOR_FIELDS)
            if (std::string(f.key) == key) field = f.field;
        details_[key] = {view_.add_drawn(r, 32, label,
                                         [this, field](HDC dc, const RECT& rc, const Palette& p) {
                                             paint_swatch(dc, rc, style_.*field, Theme{p.dark, p.text, p.bg, p.field});
                                         }),
                         "color"};
        view_.add_button(r, L"Change…", [this, key] { pick_color(key); });
    };
    color_row(L"Color", L"", "text_color", -1);
    auto toggle_row = [this](const wchar_t* label, const wchar_t* description, const char* key) {
        auto r = view_.row(label, description);
        bool render::Style::* field = nullptr;
        for (auto& f : render::BOOL_FIELDS)
            if (std::string(f.key) == key) field = f.field;
        details_[key] = {view_.add_toggle(r, style_.*field,
                                          [this, field, key](bool on) {
                                              if (syncing_) return;
                                              style_.*field = on;
                                              changed(key);
                                          }),
                         "toggle"};
        return r;
    };
    row = toggle_row(L"Outline around the letters", L"Keeps text readable over bright scenes", "text_border");
    color_row(L"Outline color", L"", "text_border_color", row);

    view_.group(L"Box behind the text");
    color_row(L"Color", L"", "background_color", -1);
    row = view_.row(L"See-through", L"0% hides what's behind, 100% shows no box at all");
    view_.set_id(row, "see_through");  // Find's everyday words point at it
    see_through_ = view_.add_slider(
        row, 0, 100, see_through(style_.background_color.a), [](int v) { return std::to_wstring(v) + L"%"; },
        [this](int v) {
            style_.background_color.a = (uint8_t)std::lround((100 - v) * 255 / 100.0);
            changed("background_color");
        });
    row = toggle_row(L"Frame", L"A line around the box", "background_border");
    color_row(L"Frame color", L"", "background_border_color", row);
    auto slider_row = [this](const wchar_t* label, const wchar_t* description, const char* key, Page::RowId parent,
                             const wchar_t* unit) {
        auto r = view_.row(label, description, parent);
        const render::IntField* field = nullptr;
        for (auto& f : render::INT_FIELDS)
            if (std::string(f.key) == key) field = &f;
        std::wstring u = unit;
        details_[key] = {
            view_.add_slider(
                r, field->min, field->max, style_.*field->field, [u](int v) { return std::to_wstring(v) + u; },
                [this, field](int v) {
                    style_.*field->field = v;
                    changed(field->key);
                }),
            "slider"};
    };
    slider_row(L"Frame thickness", L"", "background_border_width", row, L" px");

    view_.group(L"Timing");
    stay_row_ = view_.row(lang::text("subtitles.stay"), L"");
    details_["linger_ms"] = {view_.add_dropdown(stay_row_, {}, -1,
                                                [this](int i) {
                                                    style_.linger_ms = step_value("linger_ms", i);
                                                    changed("linger_ms");
                                                }),
                             "steps"};
    sentences_row_ = view_.row(lang::text("subtitles.sentences"), L"");
    details_["sentences"] = {view_.add_dropdown(sentences_row_, {}, -1,
                                                [this](int i) {
                                                    style_.sentences = step_value("sentences", i);
                                                    changed("sentences");
                                                }),
                             "steps"};

    view_.group(L"Place on screen");
    row = view_.row(L"Move or resize the subtitles", L"Drag it where you want it, then press Done");
    view_.set_id(row, "place");  // Find's everyday words point at it
    view_.add_button(row, L"Move", [this] {
        if (on_move) on_move();
    });
    view_.add_button(row, L"Reset", [this] {
        if (on_reset) on_reset();
    });

    advanced_row_ = view_.advanced_row(L"Spacing between lines and sentences, outline thickness");
    // Issue #278: only with a reading speed (sync() hides its rows otherwise)
    view_.group(lang::text("subtitles.unsure"), true);
    curve_ = view_.block_row(
        200, curve_name(style_),
        [this](HDC dc, const RECT& rc, const Palette& pal) {
            if (style_.linger_ms < render::LINGER_READING)
                paint_curve(dc, rc, pal, style_, GetDpiForWindow(view_.hwnd()) / 96.0f);
        },
        &curve_row_);
    middle_row_ = view_.row(lang::text("subtitles.middle"), lang::text("subtitles.middle_about"));
    middle_ = view_.add_slider(
        middle_row_, 10, 90, style_.unsure_middle, [](int v) { return std::to_wstring(v) + L"%"; },
        [this](int v) {
            style_.unsure_middle = (v + 2) / 5 * 5;  // a drag stops at every 5: changed() moves the slider there
            changed("unsure_middle");
        });
    SendMessageW(middle_, TBM_SETLINESIZE, 0, 5);  // the arrow keys
    SendMessageW(middle_, TBM_SETPAGESIZE, 0, 10);
    details_["unsure_middle"] = {middle_, "slider"};
    steepness_row_ = view_.row(lang::text("subtitles.steepness"), lang::text("subtitles.steepness_about"));
    details_["unsure_steepness"] = {
        view_.add_slider(
            steepness_row_, 0, 20, style_.unsure_steepness, [](int v) { return std::to_wstring(v); },
            [this](int v) {
                style_.unsure_steepness = v;
                changed("unsure_steepness");
            }),
        "slider"};
    view_.group(L"Spacing", true);
    slider_row(L"Line spacing", L"Space between lines of one sentence, in % of the font", "line_spacing", -1, L"%");
    slider_row(L"Sentence spacing", L"Space between sentences, in pixels", "paragraph_spacing", -1, L" px");
    slider_row(L"Outline thickness", L"In pixels at size 28; it grows with the text", "text_border_width", -1, L" px");
    syncing_ = false;
    sync();
}

void SubtitlesPage::sync_themes() {
    bool was = syncing_;
    syncing_ = true;
    theme_ids_ = {"system"};
    SendMessageW(theme_, CB_RESETCONTENT, 0, 0);
    SendMessageW(theme_, CB_ADDSTRING, 0, (LPARAM)FOLLOW_WINDOWS);
    for (auto& t : window_.themes()) {
        theme_ids_.push_back(t.id);
        SendMessageW(theme_, CB_ADDSTRING, 0, (LPARAM)widen(t.name).c_str());
    }
    auto at = std::find(theme_ids_.begin(), theme_ids_.end(), window_.theme_id());
    SendMessageW(theme_, CB_SETCURSEL, at == theme_ids_.end() ? 0 : at - theme_ids_.begin(), 0);
    view_.fit_dropdown(theme_);
    syncing_ = was;
}

void SubtitlesPage::set_palette(const Palette& palette) {
    view_.set_palette(palette);
    sync();
}

void SubtitlesPage::sync() {
    bool was = syncing_;
    syncing_ = true;
    auto at = std::find(theme_ids_.begin(), theme_ids_.end(), window_.theme_id());
    SendMessageW(theme_, CB_SETCURSEL, at == theme_ids_.end() ? 0 : at - theme_ids_.begin(), 0);
    std::string picked = window_.subtitle_style();
    for (size_t i = 0; i < cards_.size(); ++i)  // picked first: the kit doesn't hide the picked card
        if (card_ids_[i] == picked) view_.set_radio(cards_[i]);
    for (size_t i = 0; i < cards_.size(); ++i)
        if (card_ids_[i] == "custom") view_.show_card(cards_[i], picked == "custom");
    for (auto& f : render::INT_FIELDS) {
        auto d = details_.find(f.key);
        if (d == details_.end() || d->second.kind != "slider") continue;
        SendMessageW(d->second.control, TBM_SETPOS, TRUE, style_.*f.field);
        view_.slider_moved(d->second.control);
    }
    SendMessageW(see_through_, TBM_SETPOS, TRUE, see_through(style_.background_color.a));
    view_.slider_moved(see_through_);
    for (auto& f : render::BOOL_FIELDS)
        SendMessageW(details_[f.key].control, BM_SETCHECK, style_.*f.field ? BST_CHECKED : BST_UNCHECKED, 0);
    auto font = std::find(fonts_list_.begin(), fonts_list_.end(), style_.font);
    SendMessageW(details_["font"].control, CB_SETCURSEL, font == fonts_list_.end() ? -1 : font - fonts_list_.begin(),
                 0);
    fill_steps("sentences");
    fill_steps("linger_ms");
    const bool reading = style_.linger_ms < render::LINGER_READING;
    view_.set_description(stay_row_, lang::text(reading                 ? "subtitles.stay_reading"
                                                : style_.linger_ms == 0 ? "subtitles.stay_never"
                                                                        : "subtitles.stay_time"));
    view_.set_description(sentences_row_,
                          lang::text(style_.sentences == render::SENTENCES_FIT ? "subtitles.sentences_fit_about"
                                                                               : "subtitles.sentences_count_about"));
    view_.set_description(advanced_row_, reading ? lang::text("subtitles.advanced_reading")
                                                 : L"Spacing between lines and sentences, outline thickness");
    for (auto r : {curve_row_, middle_row_, steepness_row_}) view_.show_row(r, reading);
    if (!IsWindowEnabled(middle_) != !(style_.unsure_steepness > 0)) {  // a straight line has no turning point
        EnableWindow(middle_, style_.unsure_steepness > 0);
        RedrawWindow(view_.hwnd(), nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);  // its label and value greyed
    }
    view_.set_description(middle_row_,
                          lang::text(style_.unsure_steepness > 0 ? "subtitles.middle_about" : "subtitles.middle_off"));
    SetWindowTextW(curve_, curve_name(style_).c_str());
    view_.arrange();  // rows nested under a toggle show or hide
    redraw_samples();
    syncing_ = was;
}

void SubtitlesPage::fill_steps(const std::string& key) {
    bool lines = key == "sentences";
    int now = lines ? style_.sentences : style_.linger_ms;
    std::vector<int> steps = lines ? std::vector<int>(std::begin(LINE_STEPS), std::end(LINE_STEPS))
                                   : std::vector<int>(std::begin(LINGER_STEPS), std::end(LINGER_STEPS));
    if (std::find(steps.begin(), steps.end(), now) == steps.end())  // set by hand in settings.ini or over IPC
        steps.insert(std::find_if(steps.begin(), steps.end(),
                                  [&](int s) { return lines ? s > now && s != 0 : s > now || s == 0; }),
                     now);
    HWND h = details_[key].control;
    SendMessageW(h, CB_RESETCONTENT, 0, 0);
    for (int s : steps)
        SendMessageW(h, CB_ADDSTRING, 0,
                     (LPARAM)(!lines                       ? time_words(s)
                              : s == render::SENTENCES_FIT ? lang::text("subtitles.sentences_fit")
                                                           : std::to_wstring(s))
                         .c_str());
    SendMessageW(h, CB_SETCURSEL, std::find(steps.begin(), steps.end(), now) - steps.begin(), 0);
    view_.fit_dropdown(h);  // "Normal reading (225 words a minute)" whole: the speed tells the three apart (Ada)
    steps_[key] = std::move(steps);
}

int SubtitlesPage::step_value(const std::string& key, int item) const {
    auto& steps = steps_.at(key);
    return steps[(size_t)std::clamp(item, 0, (int)steps.size() - 1)];
}

void SubtitlesPage::redraw_samples() {
    InvalidateRect(preview_, nullptr, FALSE);
    InvalidateRect(curve_, nullptr, FALSE);
    for (HWND c : cards_) InvalidateRect(c, nullptr, FALSE);
    for (auto& [key, d] : details_)
        if (d.kind == "color") InvalidateRect(d.control, nullptr, FALSE);
}

void SubtitlesPage::changed(const char* key) {
    if (syncing_) return;
    std::string value;
    for (auto& [k, v] : presets::style_values(style_))
        if (k == key) value = v;
    LOG_INFO(log_, "style %s = %s", key, value.c_str());
    changed_();
    sync();  // "Custom" now, maybe; the samples
}

void SubtitlesPage::pick_color(const std::string& key) {
    const render::ColorField* field = nullptr;
    for (auto& f : render::COLOR_FIELDS)
        if (key == f.key) field = &f;
    if (!field) return;
    std::wstring title = widen(key);
    for (auto& [k, d] : details_)
        if (k == key) {  // the swatch is named by its row's label
            title.resize((size_t)GetWindowTextLengthW(d.control));
            GetWindowTextW(d.control, title.data(), (int)title.size() + 1);
        }
    pick_color_(
        title, style_.*field->field,
        [this, field](color::Rgba c) {  // live, while the user picks
            style_.*field->field = c;
            changed_();
            redraw_samples();
        },
        [this, field](bool ok) {
            std::string value = color::format(style_.*field->field);
            if (ok) changed(field->key);
            return std::string(field->key) + "=" + value;
        });
}

bool SubtitlesPage::pick(const std::string& key) {
    for (auto& f : render::COLOR_FIELDS)
        if (key == f.key) return pick_color(key), true;
    return false;
}

bool SubtitlesPage::get(const std::string& key, std::string& out) const {
    auto d = details_.find(key);
    if (d == details_.end()) return false;
    for (auto& [k, v] : presets::style_values(style_))  // every control shows the style as it is
        if (k == key) out = v;
    return true;
}

bool SubtitlesPage::set(const std::string& key, const std::string& value) {
    auto d = details_.find(key);
    if (d == details_.end()) return false;
    const Detail& c = d->second;
    if (c.kind == "color") {
        color::Rgba color;
        if (!color::parse(value, color)) return false;
        for (auto& f : render::COLOR_FIELDS)
            if (key == f.key) style_.*f.field = color;
        changed(key.c_str());  // what the picker does when the user clicks OK
        return true;
    }
    if (c.kind == "toggle") {
        if (value != "true" && value != "false") return false;
        SendMessageW(c.control, BM_SETCHECK, value == "true" ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(view_.hwnd(), WM_COMMAND, MAKEWPARAM(0, BN_CLICKED), (LPARAM)c.control);  // as a click
        return true;
    }
    if (c.kind == "font") {
        auto at = std::find(fonts_list_.begin(), fonts_list_.end(), widen(value));
        if (at == fonts_list_.end()) return false;
        SendMessageW(c.control, CB_SHOWDROPDOWN, FALSE, 0);
        SendMessageW(c.control, CB_SETCURSEL, at - fonts_list_.begin(), 0);
        SendMessageW(view_.hwnd(), WM_COMMAND, MAKEWPARAM(0, CBN_SELCHANGE), (LPARAM)c.control);
        return true;
    }
    char* end;
    long v = strtol(value.c_str(), &end, 10);
    if (*end || end == value.c_str()) return false;
    if (c.kind == "steps") {
        auto& steps = steps_[key];
        auto at = std::find(steps.begin(), steps.end(), (int)v);
        if (at == steps.end()) return false;
        SendMessageW(c.control, CB_SHOWDROPDOWN, FALSE, 0);
        SendMessageW(c.control, CB_SETCURSEL, at - steps.begin(), 0);
        SendMessageW(view_.hwnd(), WM_COMMAND, MAKEWPARAM(0, CBN_SELCHANGE), (LPARAM)c.control);
        return true;
    }
    int lo = (int)SendMessageW(c.control, TBM_GETRANGEMIN, 0, 0),
        hi = (int)SendMessageW(c.control, TBM_GETRANGEMAX, 0, 0);
    if (v < lo || v > hi) return false;
    SendMessageW(c.control, TBM_SETPOS, TRUE, v);
    SendMessageW(view_.hwnd(), WM_HSCROLL, 0, (LPARAM)c.control);  // as a drag
    return true;
}

}  // namespace rty::app
