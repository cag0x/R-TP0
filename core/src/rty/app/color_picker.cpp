/// @file
/// Implementation of rty/app/color_picker.h.
/// @ingroup app
#define _USE_MATH_DEFINES  // M_PI, for MSVC too
#include "rty/app/color_picker.h"
#include "rty/app/app_icon.h"
#include "rty/core/utf8.h"
#include <objidl.h>  // gdiplus.h needs IStream, which WIN32_LEAN_AND_MEAN leaves out
#include <gdiplus.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace rty::app {

namespace {

// Layout, in client pixels.
const int DISC_CX = 150;               ///< the circle's center, x
const int DISC_CY = 170;               ///< the circle's center, y
const int DISC_R = 120;                ///< the circle's radius
const int LABEL_X = 296;               ///< the rows' labels, left edge
const int BAR_X = 330;                 ///< the sliders, left edge
const int BAR_W = 150;                 ///< a slider's width
const int BAR_H = 18;                  ///< a slider's height
const int BOX_X = 494;                 ///< the number boxes, left edge
const int BOX_W = 60;                  ///< a number box's width
const int MODE_Y = 24;                 ///< the HSV/HSL/RGB buttons, top edge
const int ROW_Y0 = 76;                 ///< the first row's top edge
const int ROW_H = 38;                  ///< a row's height
const int HEX_Y = ROW_Y0 + 4 * ROW_H;  ///< the hex box's top edge, after three components and alpha
const int PREVIEW_Y = HEX_Y + 42;      ///< the preview swatch's top edge
const int CLIENT_W = 580;              ///< the window's client width
const int CLIENT_H = 370;              ///< the window's client height
const int MODE_ID = 100;               ///< + index: a mode button's control id
const int BOX_ID = 200;                ///< + row: a number box's control id
const int HEX_ID = 300;                ///< the hex box's control id
const DWORD DWMWA_DARK_MODE = 20;      ///< DWMWA_USE_IMMERSIVE_DARK_MODE

const char* const MODE_NAMES[] = {"hsv", "hsl", "rgb"};                                  ///< by Mode, for IPC
const wchar_t* const MODE_LABELS[] = {L"HSV", L"HSL", L"RGB"};                           ///< by Mode, the buttons
const char* const ROW_KEYS[3][3] = {{"h", "s", "v"}, {"h", "s", "l"}, {"r", "g", "b"}};  ///< by Mode, row: for IPC
const double ROW_MAX[3][3] = {{360, 100, 100}, {360, 100, 100}, {255, 255, 255}};        ///< by Mode, row: box maximum

/// A row's top edge.
/// @param row 0-2 the components, 3 alpha.
/// @return Its y, in client pixels.
int row_y(int row) { return ROW_Y0 + row * ROW_H; }
/// A color for GDI+.
/// @param c The color.
/// @return It, alpha kept.
Gdiplus::Color gdip(color::Rgba c) { return Gdiplus::Color(c.a, c.r, c.g, c.b); }
/// A GDI color for GDI+.
/// @param c The color.
/// @return It, opaque.
Gdiplus::Color gdip(COLORREF c) { return Gdiplus::Color(255, GetRValue(c), GetGValue(c), GetBValue(c)); }

/// Fills a rectangle with a checkerboard, the background that shows transparency.
/// @param g Where to draw.
/// @param r The rectangle.
/// @param dark True for the dark theme's greys.
void fill_checker(Gdiplus::Graphics& g, const Gdiplus::Rect& r, bool dark) {
    Gdiplus::SolidBrush light(dark ? Gdiplus::Color(255, 72, 72, 72) : Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush shade(dark ? Gdiplus::Color(255, 44, 44, 44) : Gdiplus::Color(255, 204, 204, 204));
    const int cell = 6;
    g.FillRectangle(&light, r);
    g.SetClip(r);
    for (int y = r.Y; y < r.Y + r.Height; y += cell)
        for (int x = r.X + ((y - r.Y) / cell % 2) * cell; x < r.X + r.Width; x += 2 * cell)
            g.FillRectangle(&shade, x, y, cell, cell);
    g.ResetClip();
}

}  // namespace

void paint_swatch(HDC dc, const RECT& rc, color::Rgba c, const Theme& theme) {
    Gdiplus::Graphics g(dc);
    Gdiplus::Rect r(rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top);
    fill_checker(g, r, theme.dark);
    Gdiplus::SolidBrush brush(gdip(c));
    g.FillRectangle(&brush, r);
    Gdiplus::Pen border(theme.dark ? Gdiplus::Color(255, 110, 110, 110) : Gdiplus::Color(255, 160, 160, 160));
    g.DrawRectangle(&border, r.X, r.Y, r.Width - 1, r.Height - 1);
}

ColorPicker::ColorPicker(HINSTANCE inst, HWND owner, const std::wstring& title, color::Rgba initial, const Theme& theme,
                         std::function<void(color::Rgba)> on_change, std::function<void(bool)> on_close,
                         const logging::Logger& parent)
    : log_("ColorPicker", parent),
      on_change_(std::move(on_change)),
      on_close_(std::move(on_close)),
      original_(initial) {
    set_rgb(initial);

    WNDCLASSW wc{};
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"rty-color-picker";
    RegisterClassW(&wc);  // fails harmlessly when already registered

    NONCLIENTMETRICSW ncm{};
    ncm.cbSize = sizeof ncm;
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
    ui_font_ = CreateFontIndirectW(&ncm.lfMessageFont);

    // shortcut: the picker's layout and drawing are in pixels at 100 %, so it's made DPI unaware and Windows scales it
    // (blurry at 150 %); px() throughout would make it sharp.
    DPI_AWARENESS_CONTEXT was = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE);
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    RECT frame{0, 0, CLIENT_W, CLIENT_H};
    AdjustWindowRect(&frame, style, FALSE);
    RECT o;
    GetWindowRect(owner, &o);
    int w = frame.right - frame.left, h = frame.bottom - frame.top;
    wnd_ = CreateWindowExW(0, wc.lpszClassName, title.c_str(), style, (o.left + o.right - w) / 2,
                           (o.top + o.bottom - h) / 2, w, h, owner, nullptr, inst, this);
    set_app_icon(wnd_);

    auto make = [&](const wchar_t* cls, const wchar_t* text, DWORD s, int x, int y, int cw, int ch, int id) {
        HWND hw = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | s, x, y, cw, ch, wnd_, (HMENU)(INT_PTR)id, inst,
                                  nullptr);
        SendMessageW(hw, WM_SETFONT, (WPARAM)ui_font_, FALSE);
        return hw;
    };
    for (int i = 0; i < 3; ++i)
        mode_buttons_[i] =
            make(L"BUTTON", MODE_LABELS[i], BS_AUTORADIOBUTTON | BS_PUSHLIKE | (i == 0 ? WS_GROUP | WS_TABSTOP : 0),
                 BAR_X + i * 76, MODE_Y, 70, 28, MODE_ID + i);
    for (int row = 0; row < 4; ++row)
        boxes_[row] =
            make(L"EDIT", L"", ES_NUMBER | WS_BORDER | WS_TABSTOP, BOX_X, row_y(row) - 3, BOX_W, 24, BOX_ID + row);
    hex_box_ = make(L"EDIT", L"", WS_BORDER | WS_TABSTOP, BAR_X, HEX_Y - 3, 120, 24, HEX_ID);
    SendMessageW(hex_box_, EM_SETLIMITTEXT, 9, 0);
    ok_button_ = make(L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, CLIENT_W - 184, CLIENT_H - 44, 80, 28, IDOK);
    cancel_button_ =
        make(L"BUTTON", L"Cancel", BS_PUSHBUTTON | WS_TABSTOP, CLIENT_W - 96, CLIENT_H - 44, 80, 28, IDCANCEL);

    SetThreadDpiAwarenessContext(was);
    set_theme(theme);
    set_mode("hsv");
    ShowWindow(wnd_, SW_SHOW);
    SetFocus(boxes_[0]);  // keyboard use starts here: Tab, Enter (OK) and Esc (Cancel) work from it (#210)
    LOG_DEBUG(log_, "opened at %s", color::format(initial).c_str());
}

ColorPicker::~ColorPicker() {
    DestroyWindow(wnd_);
    DeleteObject(ui_font_);
    DeleteObject(bg_brush_);
    DeleteObject(field_brush_);
}

color::Rgba ColorPicker::color() const {
    return mode_ == Mode::Hsl ? color::from_hsl(hsl_, alpha_) : color::from_hsv(hsv_, alpha_);
}

void ColorPicker::set_theme(const Theme& theme) {
    theme_ = theme;
    DeleteObject(bg_brush_);
    DeleteObject(field_brush_);
    bg_brush_ = CreateSolidBrush(theme.bg);
    field_brush_ = CreateSolidBrush(theme.field);
    BOOL dark = theme.dark;
    DwmSetWindowAttribute(wnd_, DWMWA_DARK_MODE, &dark, sizeof dark);
    for (HWND b : {mode_buttons_[0], mode_buttons_[1], mode_buttons_[2], ok_button_, cancel_button_})
        SetWindowTheme(b, theme.dark ? L"DarkMode_Explorer" : nullptr, nullptr);
    for (HWND b : {boxes_[0], boxes_[1], boxes_[2], boxes_[3], hex_box_})
        SetWindowTheme(b, theme.dark ? L"DarkMode_CFD" : nullptr, nullptr);
    SetWindowPos(wnd_, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

bool ColorPicker::set_mode(const std::string& mode) {
    int m = mode == "hsv" ? 0 : mode == "hsl" ? 1 : mode == "rgb" ? 2 : -1;
    if (m < 0) return false;
    if (m == (int)Mode::Hsl && mode_ != Mode::Hsl) hsl_ = color::to_hsl(hsv_);
    mode_ = (Mode)m;
    CheckRadioButton(wnd_, MODE_ID, MODE_ID + 2, MODE_ID + m);
    sync_boxes(-1);
    InvalidateRect(wnd_, nullptr, FALSE);
    return true;
}

std::string ColorPicker::mode() const { return MODE_NAMES[(int)mode_]; }

double ColorPicker::row_max(int row) const { return row == 3 ? 100 : ROW_MAX[(int)mode_][row]; }

double ColorPicker::component(int row) const {
    if (row == 3) return alpha_ * 100 / 255.0;
    switch (mode_) {
    case Mode::Hsv:
        return row == 0 ? hsv_.h : (row == 1 ? hsv_.s : hsv_.v) * 100;
    case Mode::Hsl:
        return row == 0 ? hsl_.h : (row == 1 ? hsl_.s : hsl_.l) * 100;
    default: {
        color::Rgba c = color();
        return row == 0 ? c.r : row == 1 ? c.g : c.b;
    }
    }
}

void ColorPicker::set_component(int row, double value) {
    value = std::clamp(value, 0.0, row_max(row));
    double t = value / row_max(row);
    if (row == 3) {
        alpha_ = (uint8_t)std::lround(t * 255);
        return;
    }
    switch (mode_) {
    case Mode::Hsv:
        (row == 0 ? hsv_.h : row == 1 ? hsv_.s : hsv_.v) = row == 0 ? value : t;
        break;
    case Mode::Hsl:
        (row == 0 ? hsl_.h : row == 1 ? hsl_.s : hsl_.l) = row == 0 ? value : t;
        hsv_ = color::to_hsv(hsl_);
        break;
    case Mode::Rgb: {
        color::Rgba c = color();
        (row == 0 ? c.r : row == 1 ? c.g : c.b) = (uint8_t)std::lround(value);
        set_rgb(c);
        break;
    }
    }
}

/// From an RGB color (a typed hex, an RGB slider), keeping hue and saturation where the color has none.
/// @param c The color.
void ColorPicker::set_rgb(color::Rgba c) {
    color::Hsv n = color::to_hsv(c);
    if (n.s == 0) n.h = hsv_.h;  // grey: no hue of its own
    if (n.v == 0) n.s = hsv_.s;  // black: no saturation either
    hsv_ = n;
    alpha_ = c.a;
    if (mode_ == Mode::Hsl) hsl_ = color::to_hsl(hsv_);
}

/// The color at position t (0..1) along a bar, the other components as they are now.
/// @param row 0-2 a component bar, 3 alpha.
/// @param t The position, 0 at the left.
/// @return The color there.
color::Rgba ColorPicker::bar_color(int row, double t) const {
    if (row == 3) {
        color::Rgba c = color();
        c.a = (uint8_t)std::lround(t * 255);
        return c;
    }
    double value = t * row_max(row);
    switch (mode_) {
    case Mode::Hsv: {
        color::Hsv h = row == 0 ? color::Hsv{value, 1, 1} : hsv_;  // the hue bar shows pure hues
        if (row == 1) h.s = t;
        if (row == 2) h.v = t;
        return color::from_hsv(h, 255);
    }
    case Mode::Hsl: {
        color::Hsl h = row == 0 ? color::Hsl{value, 1, 0.5} : hsl_;
        if (row == 1) h.s = t;
        if (row == 2) h.l = t;
        return color::from_hsl(h, 255);
    }
    default: {
        color::Rgba c = color();
        c.a = 255;
        (row == 0 ? c.r : row == 1 ? c.g : c.b) = (uint8_t)std::lround(value);
        return c;
    }
    }
}

void ColorPicker::sync_boxes(int skip_box) {
    syncing_ = true;
    for (int row = 0; row < 4; ++row) {
        if (row == skip_box) continue;
        SetWindowTextW(boxes_[row], std::to_wstring(std::lround(component(row))).c_str());
    }
    if (skip_box != HEX_ID) SetWindowTextW(hex_box_, widen(color::format(color())).c_str());
    syncing_ = false;
}

void ColorPicker::changed(int skip_box) {
    sync_boxes(skip_box);
    InvalidateRect(wnd_, nullptr, FALSE);
    on_change_(color());
}

void ColorPicker::on_command(int id, WORD code) {
    if (code == BN_CLICKED && id >= MODE_ID && id < MODE_ID + 3) {
        set_mode(MODE_NAMES[id - MODE_ID]);
        return;
    }
    if (code == BN_CLICKED && (id == IDOK || id == IDCANCEL)) {
        finish(id == IDOK);
        return;
    }
    if (code != EN_CHANGE || syncing_) return;
    wchar_t text[16] = L"";
    if (id == HEX_ID) {
        GetWindowTextW(hex_box_, text, 16);
        color::Rgba c;
        if (!color::parse(narrow(text), c)) return;  // half-typed: wait
        set_rgb(c);
        changed(HEX_ID);
        return;
    }
    int row = id - BOX_ID;
    if (row < 0 || row > 3) return;
    GetWindowTextW(boxes_[row], text, 16);
    wchar_t* end;
    long v = wcstol(text, &end, 10);
    if (*end || end == text || v < 0 || v > row_max(row)) return;  // out of range or half-typed: wait
    set_component(row, v);
    changed(row);
}

void ColorPicker::finish(bool ok) {
    if (done_) return;
    done_ = true;
    if (!ok) on_change_(original_);
    ShowWindow(wnd_, SW_HIDE);
    LOG_DEBUG(log_, "%s with %s", ok ? "ok" : "cancelled", color::format(ok ? color() : original_).c_str());
    on_close_(ok);
}

bool ColorPicker::type(const std::string& field, const std::string& text) {
    HWND box = field == "hex" ? hex_box_ : field == "a" ? boxes_[3] : nullptr;
    for (int row = 0; row < 3; ++row)
        if (field == ROW_KEYS[(int)mode_][row]) box = boxes_[row];
    if (!box) return false;
    SetWindowTextW(box, widen(text).c_str());  // sends EN_CHANGE, as typing would
    return true;
}

void ColorPicker::click(int x, int y) {
    SendMessageW(wnd_, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y));
    SendMessageW(wnd_, WM_LBUTTONUP, 0, MAKELPARAM(x, y));
}

std::string ColorPicker::state() const {
    std::string s = "mode=" + mode() + " color=" + color::format(color());
    for (int row = 0; row < 3; ++row)
        s += std::string(" ") + ROW_KEYS[(int)mode_][row] + "=" + std::to_string(std::lround(component(row)));
    return s + " a=" + std::to_string(std::lround(component(3)));
}

int ColorPicker::hit(int x, int y) const {
    if (std::hypot(x - DISC_CX, y - DISC_CY) <= DISC_R + 6) return 4;
    for (int row = 0; row < 4; ++row)
        if (x >= BAR_X - 6 && x < BAR_X + BAR_W + 6 && y >= row_y(row) - 6 && y < row_y(row) + BAR_H + 6) return row;
    return -1;
}

void ColorPicker::drag_to(int target, int x, int y) {
    if (target == 4) {
        double dx = x - DISC_CX, dy = DISC_CY - y;
        double hue = std::atan2(dy, dx) * 180 / M_PI;
        if (hue < 0) hue += 360;
        double sat = std::min(std::hypot(dx, dy) / DISC_R, 1.0);
        if (mode_ == Mode::Hsl) {
            hsl_.h = hue, hsl_.s = sat;
            hsv_ = color::to_hsv(hsl_);
        } else {
            hsv_.h = hue, hsv_.s = sat;
        }
    } else {
        set_component(target, std::clamp((x - BAR_X) / double(BAR_W - 1), 0.0, 1.0) * row_max(target));
    }
    changed(-1);
}

/// The circle: hue around, saturation outward, at the current value (or lightness in HSL mode).
void ColorPicker::update_disc() {
    bool hsl = mode_ == Mode::Hsl;
    double third = hsl ? hsl_.l : hsv_.v;
    if (disc_ && disc_hsl_ == hsl && disc_third_ == third) return;
    disc_hsl_ = hsl, disc_third_ = third;
    int size = 2 * DISC_R + 2;
    disc_ = std::make_unique<Gdiplus::Bitmap>(size, size, PixelFormat32bppPARGB);
    Gdiplus::Rect all(0, 0, size, size);
    Gdiplus::BitmapData data;
    disc_->LockBits(&all, Gdiplus::ImageLockModeWrite, PixelFormat32bppPARGB, &data);
    for (int y = 0; y < size; ++y) {
        auto* row = (uint32_t*)((BYTE*)data.Scan0 + y * data.Stride);
        for (int x = 0; x < size; ++x) {
            double dx = x + 0.5 - (DISC_R + 1), dy = (DISC_R + 1) - (y + 0.5);
            double dist = std::hypot(dx, dy);
            double edge = std::clamp(DISC_R + 0.5 - dist, 0.0, 1.0);  // one soft pixel at the rim
            if (edge == 0) {
                row[x] = 0;
                continue;
            }
            double hue = std::atan2(dy, dx) * 180 / M_PI;
            if (hue < 0) hue += 360;
            double sat = std::min(dist / DISC_R, 1.0);
            color::Rgba c = hsl ? color::from_hsl({hue, sat, third}, 255) : color::from_hsv({hue, sat, third}, 255);
            uint32_t a = (uint32_t)std::lround(edge * 255);
            row[x] = a << 24 | (c.r * a / 255) << 16 | (c.g * a / 255) << 8 | (c.b * a / 255);  // premultiplied
        }
    }
    disc_->UnlockBits(&data);
}

void ColorPicker::paint() {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(wnd_, &ps);
    Gdiplus::Bitmap back(CLIENT_W, CLIENT_H, PixelFormat32bppPARGB);  // drawn off-screen: no flicker while dragging
    {
        Gdiplus::Graphics g(&back);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
        g.Clear(gdip(theme_.bg));

        update_disc();
        g.DrawImage(disc_.get(), DISC_CX - DISC_R - 1, DISC_CY - DISC_R - 1);
        double h = mode_ == Mode::Hsl ? hsl_.h : hsv_.h, s = mode_ == Mode::Hsl ? hsl_.s : hsv_.s;
        float mx = (float)(DISC_CX + std::cos(h * M_PI / 180) * s * DISC_R);
        float my = (float)(DISC_CY - std::sin(h * M_PI / 180) * s * DISC_R);
        Gdiplus::Pen black(Gdiplus::Color(255, 0, 0, 0), 3), white(Gdiplus::Color(255, 255, 255, 255), 1.5f);
        g.DrawEllipse(&black, mx - 7, my - 7, 14.0f, 14.0f);
        g.DrawEllipse(&white, mx - 7, my - 7, 14.0f, 14.0f);

        Gdiplus::Font font(dc, ui_font_);
        Gdiplus::SolidBrush text(gdip(theme_.text));
        for (int row = 0; row < 4; ++row) {
            std::wstring label = row == 3 ? L"A" : widen(ROW_KEYS[(int)mode_][row]);
            for (auto& ch : label) ch = towupper(ch);
            g.DrawString(label.c_str(), -1, &font, Gdiplus::PointF((float)LABEL_X, (float)row_y(row)), &text);

            Gdiplus::Rect bar(BAR_X, row_y(row), BAR_W, BAR_H);
            if (row == 3) fill_checker(g, bar, theme_.dark);
            for (int x = 0; x < BAR_W; ++x) {
                Gdiplus::SolidBrush column(gdip(bar_color(row, x / double(BAR_W - 1))));
                g.FillRectangle(&column, BAR_X + x, row_y(row), 1, BAR_H);
            }
            float tx = (float)(BAR_X + component(row) / row_max(row) * (BAR_W - 1));
            g.DrawRectangle(&black, tx - 2.5f, row_y(row) - 3.0f, 5.0f, BAR_H + 6.0f);
            g.DrawRectangle(&white, tx - 2.5f, row_y(row) - 3.0f, 5.0f, BAR_H + 6.0f);
        }
        g.DrawString(L"Hex", -1, &font, Gdiplus::PointF((float)LABEL_X, (float)HEX_Y), &text);

        // Old color on the left, new on the right.
        Gdiplus::Rect preview(BAR_X, PREVIEW_Y, BAR_W, 34);
        fill_checker(g, preview, theme_.dark);
        Gdiplus::SolidBrush old_brush(gdip(original_)), new_brush(gdip(color()));
        g.FillRectangle(&old_brush, BAR_X, PREVIEW_Y, BAR_W / 2, 34);
        g.FillRectangle(&new_brush, BAR_X + BAR_W / 2, PREVIEW_Y, BAR_W - BAR_W / 2, 34);
        g.DrawString(L"Old | New", -1, &font, Gdiplus::PointF((float)BOX_X - 6, (float)PREVIEW_Y + 8), &text);
    }
    Gdiplus::Graphics screen(dc);
    screen.DrawImage(&back, 0, 0);
    EndPaint(wnd_, &ps);
}

LRESULT CALLBACK ColorPicker::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* self = (ColorPicker*)((CREATESTRUCTW*)lp)->lpCreateParams;
        self->wnd_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
    }
    auto* self = (ColorPicker*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    return self ? self->handle(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT ColorPicker::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT:
        paint();
        return 0;
    case WM_ERASEBKGND:
        return 1;  // paint() covers everything
    case WM_LBUTTONDOWN: {
        int target = hit((short)LOWORD(lp), (short)HIWORD(lp));
        if (target < 0) return 0;
        drag_ = target;
        SetCapture(wnd_);
        drag_to(target, (short)LOWORD(lp), (short)HIWORD(lp));
        return 0;
    }
    case WM_MOUSEMOVE:
        if (drag_ >= 0) drag_to(drag_, (short)LOWORD(lp), (short)HIWORD(lp));
        return 0;
    case WM_LBUTTONUP:
        if (drag_ >= 0) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        drag_ = -1;
        return 0;
    case WM_COMMAND:
        on_command(LOWORD(wp), HIWORD(wp));
        return 0;
    case WM_CTLCOLOREDIT:
        SetTextColor((HDC)wp, theme_.text);
        SetBkColor((HDC)wp, theme_.field);
        return (LRESULT)field_brush_;
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, theme_.text);
        SetBkColor((HDC)wp, theme_.bg);
        return (LRESULT)bg_brush_;
    case WM_CLOSE:
        finish(false);
        return 0;
    }
    return DefWindowProcW(wnd_, msg, wp, lp);
}

}  // namespace rty::app
