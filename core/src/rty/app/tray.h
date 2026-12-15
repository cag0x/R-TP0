#pragma once
/// @file
/// The tray icon (issue #54's design): always there, double-click opens the settings, right-click opens a menu.
#include <windows.h>
#include <shellapi.h>
#include <functional>
#include <string>
#include <vector>

namespace rty::app {

/// @addtogroup app
/// @{

/// An entry of the tray menu.
struct TrayItem {
    std::string id;             ///< what on_pick gets; "" for a separator
    std::wstring text;          ///< what the menu shows
    std::wstring shortcut;      ///< shown on the right, as in "Start listening   Ctrl+Alt+L"; may be empty
    bool checked = false;       ///< a check mark before it
    bool bold = false;          ///< the default: what a double-click does
    bool radio = false;         ///< with checked: a dot instead of a check mark (one choice of several)
    bool grayed = false;        ///< shown but can't be picked
    std::vector<TrayItem> sub;  ///< not empty: a submenu ("Setup ›"); the entry itself isn't picked
};

/// The icon in the taskbar's corner. It lives on its owner window, which passes its messages to handle().
class Tray {
public:
    /// Adds the icon.
    /// @param owner The window that gets the icon's messages.
    /// @param tip Its tooltip.
    Tray(HWND owner, const std::wstring& tip);
    /// Removes the icon.
    ~Tray();
    Tray(const Tray&) = delete;
    Tray& operator=(const Tray&) = delete;

    /// The menu's entries, asked for each time it opens (they follow the app's state).
    std::function<std::vector<TrayItem>()> menu;
    /// A menu entry was picked; gets its id.
    std::function<void(const std::string& id)> on_pick;
    /// The icon was double-clicked.
    std::function<void()> on_open;
    /// True: balloon() only records the text and shows nothing (a test copy on its own IPC port makes no sound).
    bool quiet = false;

    /// Sets the tooltip, if it changed.
    /// @param tip The text.
    void set_tip(const std::wstring& tip);
    /// The tooltip.
    /// @return The text.
    const std::wstring& tip() const { return tip_; }
    /// Changes the icon, if it changed: the logo, or the logo with a badge.
    /// @param resource Its icon's id in app.rc: RTY_IDI_APP, RTY_IDI_TRAY_WARNING, _ERROR or _UPDATE.
    void set_icon(int resource);
    /// The icon's id in app.rc.
    /// @return It.
    int icon_id() const { return icon_id_; }
    /// The icon (tests save it as a picture).
    /// @return It; the tray keeps it.
    HICON icon() const { return icon_; }
    /// Shows a notification from the icon.
    /// @param text What it says.
    void balloon(const std::wstring& text);
    /// The last notification shown (tests).
    /// @return Its text, "" if none.
    const std::wstring& last_balloon() const { return balloon_; }
    /// Opens the menu by the icon, as a right-click does; returns when it closes.
    void open_menu();
    /// The owner window's messages for the icon: clicks, and the taskbar coming back after Explorer restarted.
    /// @param msg The message.
    /// @param wp Its wParam.
    /// @param lp Its lParam.
    /// @return True if it was the icon's.
    bool handle(UINT msg, WPARAM wp, LPARAM lp);

    static const UINT WM_TRAY = WM_APP + 30;  ///< the icon's callback message to its owner

private:
    /// Adds the icon to the taskbar (at the start, and again after Explorer restarted).
    void add();
    /// The data that names our icon, for Shell_NotifyIcon.
    /// @return It, with only the owner and id set.
    NOTIFYICONDATAW data() const;

    HWND owner_;                ///< gets the icon's messages
    HICON icon_ = nullptr;      ///< the icon
    int icon_id_ = 0;           ///< its id in app.rc
    std::wstring tip_;          ///< the tooltip
    std::wstring balloon_;      ///< the last notification
    UINT taskbar_created_ = 0;  ///< "TaskbarCreated": Explorer restarted, the icon must be added again
};

/// @}

}  // namespace rty::app
