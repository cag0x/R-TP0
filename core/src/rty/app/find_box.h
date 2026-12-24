#pragma once
/// @file
/// Find a setting (issue #79, SPEC section 1a): the search box at the top of the settings window's navigation and the
/// list of hits that drops down under it, over the navigation. The settings window gives it what can be found and
/// opens a hit; find::search() matches.
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
#include "rty/app/find.h"
#include "rty/app/shell.h"

namespace rty::app {

/// @addtogroup app
/// @{

/// The search box and its list.
class FindBox {
public:
    /// Makes the box and its (hidden) list as children of the settings window.
    /// @param inst The app's instance.
    /// @param parent The settings window.
    /// @param fonts Its fonts.
    /// @param palette Its colors.
    FindBox(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette);
    FindBox(const FindBox&) = delete;             ///< owns windows
    FindBox& operator=(const FindBox&) = delete;  ///< owns windows

    std::function<std::vector<find::Item>()> items;  ///< what can be found now (the pages change)
    std::function<void(const find::Item&)> on_open;  ///< opens a hit's page and row

    /// Places the box; the list drops down under it, as wide, at most to the bottom.
    /// @param x Left, in the window.
    /// @param y Top.
    /// @param width Width.
    /// @param bottom How far down the list may reach.
    void place(int x, int y, int width, int bottom);
    /// The box's height.
    /// @return Pixels.
    static int height() { return px(36); }
    /// Takes new colors.
    /// @param palette The theme's colors.
    void set_palette(const Palette& palette);
    /// Its keys: Up and Down choose a hit, Enter opens it, Esc clears the box, a second Esc leaves it. Ctrl+F and
    /// Ctrl+E anywhere in the window come here.
    /// @param msg A key message for the settings window.
    /// @param ctrl Whether Ctrl is held.
    /// @return True if it was the box's.
    bool key(const MSG& msg, bool ctrl);
    /// Puts the keyboard in the box, its text selected.
    void focus();
    /// Types into the box, as a user would (IPC `find`).
    /// @param text The whole text.
    void set_text(const std::wstring& text);
    /// The hits shown now.
    /// @return Them, best first.
    const std::vector<find::Hit>& hits() const { return hits_; }
    /// The line under the hits ("3 settings · …", "No settings match …"), or "" when the list is closed.
    /// @return It.
    std::wstring footer() const;
    /// The hit chosen with Up and Down.
    /// @return Its place in hits(), or -1.
    int chosen() const;
    /// Opens a hit, as Enter or a click does: its page, its row flashed; the box is cleared.
    /// @param n Its place in hits().
    /// @return False if there's no such hit.
    bool open(int n);
    /// Whether the list is shown.
    /// @return True if it is.
    bool dropped() const { return IsWindowVisible(list_panel_); }
    /// The box's edit, for focus checks.
    /// @return Its window.
    HWND edit() const { return edit_; }
    /// The list, for screenshots.
    /// @return Its window.
    HWND panel() const { return list_panel_; }

private:
    /// The line under the hits, whether the list is shown or not.
    /// @return It.
    std::wstring line() const;
    /// Searches what's typed and shows the hits (or the no-results line), or closes the list.
    void refresh();
    /// Sizes the list for its hits.
    void place_list();
    /// The box's window procedure: draws its field and magnifier, passes on the edit's changes.
    /// @param hwnd The box.
    /// @param msg The message.
    /// @param wp Its wParam.
    /// @param lp Its lParam.
    /// @return What the message wants.
    static LRESULT CALLBACK field_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    /// The list's window procedure: draws its card, shadow, hits and footer; a click opens a hit.
    /// @param hwnd The list's panel.
    /// @param msg The message.
    /// @param wp Its wParam.
    /// @param lp Its lParam.
    /// @return What the message wants.
    static LRESULT CALLBACK panel_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    /// Draws one hit (WM_DRAWITEM): its name over its place, the chosen one with an accent bar.
    /// @param d The item.
    void draw_hit(const DRAWITEMSTRUCT& d) const;

    const Fonts& fonts_;                ///< the window's fonts
    Palette palette_;                   ///< its colors
    HWND field_ = nullptr;              ///< the box: a field around the edit
    HWND edit_ = nullptr;               ///< where one types
    HWND list_panel_ = nullptr;         ///< the drop-down: card, shadow, footer
    HWND list_ = nullptr;               ///< the hits: a native list box, so screen readers read a list
    HBRUSH field_brush_ = nullptr;      ///< the edit's background
    std::vector<find::Item> found_in_;  ///< what the hits point into
    std::vector<find::Hit> hits_;       ///< what's shown
    std::wstring typed_;                ///< what was searched
    int bottom_ = 0;                    ///< how far down the list may reach
};

/// @}

}  // namespace rty::app
