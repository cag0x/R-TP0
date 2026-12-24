#pragma once
/// @file
/// The look the settings and debug windows share (issue #54's design): colors, fonts, the Windows 11 frame and the
/// navigation list on the left.
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/core/presets.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// The design's color tokens (SPEC section 4), or the system colors in high contrast mode.
struct Palette {
    bool dark = false;           ///< the dark theme
    bool high_contrast = false;  ///< Windows' high contrast mode is on: these are the system colors
    COLORREF bg = 0;             ///< the window and the navigation
    COLORREF surface = 0;        ///< cards
    COLORREF field = 0;          ///< inputs and buttons
    COLORREF text = 0;           ///< text
    COLORREF muted = 0;          ///< descriptions
    COLORREF accent = 0;         ///< the selected row's bar
    COLORREF selected = 0;       ///< the selected navigation row
    COLORREF focus = 0;          ///< the keyboard focus ring
    int radius = 8;              ///< rounded corners, pixels at 100 %
    COLORREF border = 0;         ///< card and row lines
    COLORREF accent_text = 0;    ///< text on the accent color
    COLORREF ok = 0;             ///< status: fine
    COLORREF warn = 0;           ///< status: a warning
    COLORREF error = 0;          ///< status: an error
};

/// Whether Windows' high contrast mode is on.
/// @return True if it is.
bool high_contrast();

/// The palette for a theme: its tokens, or the system colors in high contrast mode.
/// @param theme The theme, with every token (presets::resolved()).
/// @param problems If given, gets one line per token that isn't valid (built-in Light's or Dark's is used).
/// @return The colors.
Palette palette(const presets::Preset& theme, std::vector<std::string>* problems = nullptr);

/// The palette for built-in Light or Dark.
/// @param dark The dark theme.
/// @return The colors.
Palette palette(bool dark);

/// A length in pixels at 96 DPI, scaled to the screen's DPI (the app is system DPI aware).
/// @param px The length at 100 %.
/// @return The length at the current scaling.
int px(int px);

/// Draws in memory, then commits the finished picture to the screen in one step, so nothing half-drawn ever shows.
/// @param screen Where the picture goes.
/// @param area The part to draw, in the screen DC's coordinates; draw uses the same ones.
/// @param draw Draws on the memory DC it gets. It has to fill the area: the memory starts black.
void draw_and_commit(HDC screen, const RECT& area, const std::function<void(HDC)>& draw);

/// Draws a control in memory and commits it: the answer to its WM_PAINT, with WM_ERASEBKGND answered 1.
/// @param control The control; it has to know WM_PRINTCLIENT.
void commit_control(HWND control);

/// Gives a one-line text box a hint, shown in the muted text color while it's empty, also while focused. Windows has
/// the hint too (EM_SETCUEBANNER), for screen readers, but its own grey can't be read on a dark field.
/// @param edit The text box.
/// @param hint The hint.
/// @param palette The colors, read at each paint: it has to outlive the text box.
void set_hint(HWND edit, const std::wstring& hint, const Palette& palette);

/// Draws a window with its visible children in memory and commits it all in one step.
/// @param wnd The window.
/// @param paint Paints the window itself.
/// @param keep Children that stay as they are on the screen.
void commit_window(HWND wnd, const std::function<void(HDC)>& paint, const std::vector<HWND>& keep = {});

/// Draws a window with its visible children, as commit_window() does, for a WM_PRINT.
/// @param wnd The window.
/// @param mem A memory DC, the window at 0,0.
/// @param paint Paints the window itself.
/// @param screen Where the children to keep are copied from.
/// @param keep Those children.
void draw_window(HWND wnd, HDC mem, const std::function<void(HDC)>& paint, HDC screen = nullptr,
                 const std::vector<HWND>& keep = {});

/// Lays out as if the screen had this DPI (the developer flag `--dpi 144`: 150 % screenshots on a 100 % screen).
/// Call it before anything is made.
/// @param dpi The DPI; 96 is 100 %.
void set_dpi(int dpi);

/// Takes the Windows 10 paths on any Windows (the developer flag `--compat win10`): Segoe UI, Segoe MDL2 Assets, a
/// flat square frame. Call it before anything is made.
/// @param on True for the Windows 10 paths.
void set_compat_win10(bool on);

/// The fonts of the design: Segoe UI Variable (Segoe UI before Windows 11) and the system's icon font.
struct Fonts {
    HFONT text = nullptr;     ///< body text, 14 px
    HFONT title = nullptr;    ///< page titles, 28 px
    HFONT icons = nullptr;    ///< Segoe Fluent Icons (Segoe MDL2 Assets before Windows 11), 16 px
    HFONT small = nullptr;    ///< descriptions under a label, 12 px
    HFONT heading = nullptr;  ///< group headings, 14 px semibold
    std::wstring text_face;   ///< the family of text, for IPC `shell`
    std::wstring icon_face;   ///< the family of icons, for IPC `shell`
    /// Makes them.
    Fonts();
    /// Frees them.
    ~Fonts();
    Fonts(const Fonts&) = delete;
    Fonts& operator=(const Fonts&) = delete;
};

/// Whether the last style_frame() got Mica and rounded corners (Windows 11), for IPC `shell`.
/// @return False on Windows 10 or with `--compat win10`: the frame is flat and square.
bool frame_is_mica();

/// The frame of a window in the design: dark title bar in dark mode, Mica and rounded corners on Windows 11.
/// @param wnd The window.
/// @param p Its palette.
void style_frame(HWND wnd, const Palette& p);

/// Makes the navigation list: an owner-drawn list box, so screen readers read each row's name.
/// @param parent Its window.
/// @param inst The app's instance.
/// @param fonts Its fonts.
/// @return The list box.
HWND make_nav(HWND parent, HINSTANCE inst, const Fonts& fonts);

/// Draws a navigation row (WM_DRAWITEM): icon and name, the selected row with its accent bar, the focus ring.
/// @param d The row.
/// @param p The colors.
/// @param fonts The fonts.
/// @param icon Its icon's character in the icon font; 0 for none.
/// @param sub An indented row under the one above.
void draw_nav_item(const DRAWITEMSTRUCT& d, const Palette& p, const Fonts& fonts, wchar_t icon, bool sub);

/// The navigation's width, 280 px at 100 %.
/// @return The width in pixels.
inline int nav_width() { return px(280); }

/// How wide a text is in a control's font.
/// @param control The control (its WM_GETFONT font is used).
/// @param text The text.
/// @return The width in pixels.
int text_width(HWND control, const std::wstring& text);

/// The width of a check box that shows only its box: its label stays as the accessible name, clipped away. The box
/// is drawn at Windows' own scaling, not px()'s (--dpi), so this one isn't px().
/// @return The width in pixels.
inline int check_width() { return MulDiv(16, (int)GetDpiForSystem(), 96); }

/// Enter presses the button the keyboard is on, as Space does. IsDialogMessage() does so only for Windows' own look of
/// button, reached with Tab; for ours it tells the window IDOK instead. Call it first.
/// @param msg A message for one of the window's controls.
/// @return True if it was Enter on a button: handled. Held down, it presses once.
bool enter_presses(const MSG& msg);

/// Puts text on the clipboard (About's Copy details, Report a problem's Copy the report).
/// @param owner The window that copies.
/// @param text The text.
/// @return False if the clipboard couldn't be opened or filled.
bool copy_to_clipboard(HWND owner, const std::wstring& text);

/// Makes a text control a polite live region (ARIA's role=status) and tells screen readers it changed, so Narrator
/// reads its new text without moving the focus.
/// @param control The text control, its new text already set.
void announce(HWND control);

/// @}

}  // namespace rty::app
