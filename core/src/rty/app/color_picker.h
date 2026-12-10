#pragma once
#include <windows.h>
#include <functional>
#include <memory>
#include <string>
#include "rty/core/color.h"
#include "rty/core/logging.h"

namespace Gdiplus {
class Bitmap;
}

namespace rty::app {

// Colors the picker borrows from the debug window, so both follow the same theme.
struct Theme {
    bool dark = false;
    COLORREF text = 0, bg = 0, field = 0;  // field: input boxes
};

// Paints c over a checkerboard, so its transparency shows. GDI+ must be started.
void paint_swatch(HDC dc, const RECT& rc, color::Rgba c, const Theme& theme);

// A modeless color picker: a hue/saturation circle, three sliders for HSV, HSL or RGB, an alpha slider and a
// hex box. Every edit goes to on_change at once, for a live preview. OK calls on_close(true). Cancel and the
// close button restore the starting color through on_change, then call on_close(false). on_close runs inside the
// picker's own window procedure, so it must not destroy the picker directly.
class ColorPicker {
public:
    ColorPicker(HINSTANCE inst, HWND owner, const std::wstring& title, color::Rgba initial, const Theme& theme,
                std::function<void(color::Rgba)> on_change, std::function<void(bool ok)> on_close,
                const logging::Logger& parent);
    ~ColorPicker();
    ColorPicker(const ColorPicker&) = delete;
    ColorPicker& operator=(const ColorPicker&) = delete;

    HWND hwnd() const { return wnd_; }
    color::Rgba color() const;
    void set_theme(const Theme& theme);
    void finish(bool ok);  // as the OK or Cancel button

    // For tests over IPC. They go through the same paths as the mouse and keyboard.
    bool set_mode(const std::string& mode);  // "hsv", "hsl" or "rgb", like the toggle buttons
    std::string mode() const;
    bool type(const std::string& field, const std::string& text);  // into a component box ("h", "r", "a"...) or "hex"
    void click(int x, int y);                                      // a left click at client coordinates
    std::string state() const;  // "mode=... color=#RRGGBBAA <c1>=.. <c2>=.. <c3>=.. a=.."

private:
    enum class Mode { Hsv, Hsl, Rgb };

    static LRESULT CALLBACK wnd_proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT handle(UINT, WPARAM, LPARAM);
    void paint();
    void update_disc();
    int hit(int x, int y) const;  // 0-2 component bar, 3 alpha bar, 4 circle, -1 nothing
    void drag_to(int target, int x, int y);
    double row_max(int row) const;
    double component(int row) const;  // in the units its box shows
    void set_component(int row, double value);
    void set_rgb(color::Rgba c);
    color::Rgba bar_color(int row, double t) const;
    void changed(int skip_box);  // refresh boxes (except the one being typed in), redraw, report
    void sync_boxes(int skip_box);
    void on_command(int id, WORD code);

    logging::Logger log_;
    std::function<void(color::Rgba)> on_change_;
    std::function<void(bool)> on_close_;
    Theme theme_;
    HWND wnd_ = nullptr;
    HWND mode_buttons_[3]{}, boxes_[4]{}, hex_box_ = nullptr, ok_button_ = nullptr, cancel_button_ = nullptr;
    HFONT ui_font_ = nullptr;
    HBRUSH bg_brush_ = nullptr, field_brush_ = nullptr;

    // The current color, kept in the space being edited so no component is lost to rounding.
    // hsv_ is always valid; hsl_ is also kept in HSL mode, so lightness 0 or 1 doesn't lose saturation.
    Mode mode_ = Mode::Hsv;
    color::Hsv hsv_{0, 0, 0};
    color::Hsl hsl_{0, 0, 0};
    uint8_t alpha_ = 255;
    color::Rgba original_;

    std::unique_ptr<Gdiplus::Bitmap> disc_;  // the circle, redrawn only when value or lightness changes
    bool disc_hsl_ = false;
    double disc_third_ = -1;
    int drag_ = -1;
    bool syncing_ = false;  // true while sync_boxes writes boxes: their change events are ours
    bool done_ = false;
};

}  // namespace rty::app
