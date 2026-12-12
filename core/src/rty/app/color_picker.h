#pragma once
/// @file
/// The color picker the Settings page opens, and the swatch that shows a color over a checkerboard.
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

/// @addtogroup app
/// @{

/// Colors the picker borrows from the debug window, so both follow the same theme.
struct Theme {
    bool dark = false;   ///< the dark theme
    COLORREF text = 0;   ///< text
    COLORREF bg = 0;     ///< the background
    COLORREF field = 0;  ///< input boxes
};

/// Paints c over a checkerboard, so its transparency shows. GDI+ must be started.
/// @param dc Where to paint.
/// @param rc The swatch's rectangle.
/// @param c The color.
/// @param theme The checkerboard and border follow its dark or light.
void paint_swatch(HDC dc, const RECT& rc, color::Rgba c, const Theme& theme);

/// A modeless color picker: a hue/saturation circle, three sliders for HSV, HSL or RGB, an alpha slider and a
/// hex box. Every edit goes to on_change at once, for a live preview. OK calls on_close(true). Cancel and the
/// close button restore the starting color through on_change, then call on_close(false). on_close runs inside the
/// picker's own window procedure, so it must not destroy the picker directly.
class ColorPicker {
public:
    /// Opens the picker, shown.
    /// @param inst The app's instance.
    /// @param owner The window it stays above.
    /// @param title Its title.
    /// @param initial The color it starts at, and goes back to on Cancel.
    /// @param theme Its colors.
    /// @param on_change Called with every edit.
    /// @param on_close Called when it closes, with true for OK.
    /// @param parent The logger this one derives from.
    ColorPicker(HINSTANCE inst, HWND owner, const std::wstring& title, color::Rgba initial, const Theme& theme,
                std::function<void(color::Rgba)> on_change, std::function<void(bool)> on_close,
                const logging::Logger& parent);
    /// Closes the window.
    ~ColorPicker();
    ColorPicker(const ColorPicker&) = delete;
    ColorPicker& operator=(const ColorPicker&) = delete;

    /// The window's handle.
    /// @return The handle.
    HWND hwnd() const { return wnd_; }
    /// The color picked so far.
    /// @return The color.
    color::Rgba color() const;
    /// Recolors the picker when the debug window's theme changes.
    /// @param theme The new colors.
    void set_theme(const Theme& theme);
    /// Closes it as the OK or Cancel button does.
    /// @param ok True for OK.
    void finish(bool ok);

    // For tests over IPC. They go through the same paths as the mouse and keyboard.
    /// Switches the sliders' color space, like the toggle buttons.
    /// @param mode "hsv", "hsl" or "rgb".
    /// @return False for any other mode.
    bool set_mode(const std::string& mode);
    /// The sliders' color space.
    /// @return "hsv", "hsl" or "rgb".
    std::string mode() const;
    /// Types into a box, replacing its text.
    /// @param field A component box ("h", "r", "a"...) or "hex".
    /// @param text The text.
    /// @return False if there is no such box in this mode.
    bool type(const std::string& field, const std::string& text);
    /// A left click.
    /// @param x In client coordinates.
    /// @param y In client coordinates.
    void click(int x, int y);
    /// The picker's state, for IPC.
    /// @return "mode=... color=#RRGGBBAA <c1>=.. <c2>=.. <c3>=.. a=..".
    std::string state() const;

private:
    /// The color space the sliders edit.
    enum class Mode {
        Hsv,  ///< hue, saturation, value
        Hsl,  ///< hue, saturation, lightness
        Rgb   ///< red, green, blue
    };

    /// The window's procedure; forwards to handle().
    /// @wndproc
    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    /// The window's messages.
    /// @winmsg
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);
    /// Draws the circle, the sliders and the preview.
    void paint();
    /// Redraws disc_ for the current value (or lightness).
    void update_disc();
    /// What a point is on.
    /// @param x In client coordinates.
    /// @param y In client coordinates.
    /// @return 0-2 a component bar, 3 the alpha bar, 4 the circle, -1 nothing.
    int hit(int x, int y) const;
    /// Moves what's being dragged to a point.
    /// @param target As hit() returns.
    /// @param x In client coordinates.
    /// @param y In client coordinates.
    void drag_to(int target, int x, int y);
    /// A row's maximum, in the units its box shows.
    /// @param row 0-2 a component, 3 alpha.
    /// @return The maximum.
    double row_max(int row) const;
    /// A component's value.
    /// @param row 0-2 a component, 3 alpha.
    /// @return It, in the units its box shows.
    double component(int row) const;
    /// Sets a component.
    /// @param row 0-2 a component, 3 alpha.
    /// @param value In the units its box shows.
    void set_component(int row, double value);
    /// Sets the color from RGB.
    /// @param c The color.
    void set_rgb(color::Rgba c);
    /// The color along a bar.
    /// @param row 0-2 a component bar, 3 alpha.
    /// @param t The position, 0 at the left.
    /// @return The color there.
    color::Rgba bar_color(int row, double t) const;
    /// After an edit: refresh the boxes (except the one being typed in), redraw, report to on_change_.
    /// @param skip_box The box being typed in, or -1.
    void changed(int skip_box);
    /// Writes the color into the boxes.
    /// @param skip_box The box being typed in, or -1.
    void sync_boxes(int skip_box);
    /// A WM_COMMAND from a button or box.
    /// @param id The control's id.
    /// @param code The notification code.
    void on_command(int id, WORD code);

    logging::Logger log_;                         ///< the picker's logger
    std::function<void(color::Rgba)> on_change_;  ///< called with every edit
    std::function<void(bool)> on_close_;          ///< called on close, true for OK
    Theme theme_;                                 ///< its colors
    HWND wnd_ = nullptr;                          ///< the window
    HWND mode_buttons_[3]{};                      ///< HSV, HSL, RGB
    HWND boxes_[4]{};                             ///< the three components' and alpha's number boxes
    HWND hex_box_ = nullptr;                      ///< the hex box
    HWND ok_button_ = nullptr;                    ///< OK
    HWND cancel_button_ = nullptr;                ///< Cancel
    HFONT ui_font_ = nullptr;                     ///< the controls' font
    HBRUSH bg_brush_ = nullptr;                   ///< the background
    HBRUSH field_brush_ = nullptr;                ///< the boxes' background

    /// The current color, kept in the space being edited so no component is lost to rounding.
    /// hsv_ is always valid; hsl_ is also kept in HSL mode, so lightness 0 or 1 doesn't lose saturation.
    Mode mode_ = Mode::Hsv;    ///< the sliders' color space
    color::Hsv hsv_{0, 0, 0};  ///< the color, always valid
    color::Hsl hsl_{0, 0, 0};  ///< the color, kept in HSL mode
    uint8_t alpha_ = 255;      ///< its alpha
    color::Rgba original_;     ///< the starting color, for Cancel

    std::unique_ptr<Gdiplus::Bitmap> disc_;  ///< the circle, redrawn only when value or lightness changes
    bool disc_hsl_ = false;                  ///< disc_ was drawn for HSL
    double disc_third_ = -1;                 ///< the value or lightness disc_ was drawn at
    int drag_ = -1;                          ///< what's being dragged, as hit() returns; -1 none
    bool syncing_ = false;                   ///< true while sync_boxes writes boxes: their change events are ours
    bool done_ = false;                      ///< closed: on_close_ has run
};

/// @}

}  // namespace rty::app
