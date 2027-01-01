/// @file
/// Implementation of rty/app/tray.h.
/// @ingroup app
#include "rty/app/tray.h"
#include <commctrl.h>
#include <functional>
#include <shellapi.h>
#include "rty/app/app_icon.h"

namespace rty::app {

static const UINT TRAY_ID = 1;  ///< our one icon's id

/// An icon of app.rc (the logo C2, or it with a badge) at the small icon size the screen's scaling asks for.
/// @param resource Its id.
/// @return The icon.
static HICON load_icon(int resource) {
    int size = GetSystemMetrics(SM_CXSMICON);
    HICON icon = nullptr;
    LoadIconWithScaleDown(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(resource), size, size, &icon);
    return icon;
}

Tray::Tray(HWND owner, const std::wstring& tip) : owner_(owner), tip_(tip) {
    icon_ = load_icon(RTY_IDI_APP);
    icon_id_ = RTY_IDI_APP;
    taskbar_created_ = RegisterWindowMessageW(L"TaskbarCreated");
    add();
}

Tray::~Tray() {
    NOTIFYICONDATAW d = data();
    Shell_NotifyIconW(NIM_DELETE, &d);
    DestroyIcon(icon_);
}

NOTIFYICONDATAW Tray::data() const {
    NOTIFYICONDATAW d{};
    d.cbSize = sizeof d;
    d.hWnd = owner_;
    d.uID = TRAY_ID;
    return d;
}

void Tray::add() {
    NOTIFYICONDATAW d = data();
    d.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    d.uCallbackMessage = WM_TRAY;
    d.hIcon = icon_;
    wcsncpy(d.szTip, tip_.c_str(), std::size(d.szTip) - 1);
    Shell_NotifyIconW(NIM_ADD, &d);
    d.uVersion = NOTIFYICON_VERSION_4;  // lParam carries the event, wParam the place
    Shell_NotifyIconW(NIM_SETVERSION, &d);
}

void Tray::set_tip(const std::wstring& tip) {
    if (tip == tip_) return;
    tip_ = tip;
    NOTIFYICONDATAW d = data();
    d.uFlags = NIF_TIP | NIF_SHOWTIP;
    wcsncpy(d.szTip, tip_.c_str(), std::size(d.szTip) - 1);
    Shell_NotifyIconW(NIM_MODIFY, &d);
}

void Tray::set_icon(int resource) {
    if (resource == icon_id_) return;
    HICON icon = load_icon(resource);
    if (!icon) return;
    NOTIFYICONDATAW d = data();
    d.uFlags = NIF_ICON;
    d.hIcon = icon;
    Shell_NotifyIconW(NIM_MODIFY, &d);
    DestroyIcon(icon_);
    icon_ = icon;
    icon_id_ = resource;
}

void Tray::balloon(const std::wstring& text) {
    balloon_ = text;
    if (quiet) return;
    NOTIFYICONDATAW d = data();
    d.uFlags = NIF_INFO;
    d.dwInfoFlags = NIIF_USER | NIIF_LARGE_ICON;
    d.hBalloonIcon = icon_;
    wcsncpy(d.szInfoTitle, L"R-TP0", std::size(d.szInfoTitle) - 1);
    wcsncpy(d.szInfo, text.c_str(), std::size(d.szInfo) - 1);
    Shell_NotifyIconW(NIM_MODIFY, &d);
}

void Tray::open_menu() {
    if (!menu) return;
    std::vector<TrayItem> items = menu();
    std::vector<std::string> ids;  // a picked command is its index here, plus 1
    std::function<HMENU(const std::vector<TrayItem>&)> build = [&](const std::vector<TrayItem>& list) {
        HMENU m = CreatePopupMenu();
        for (auto& it : list) {
            if (it.id.empty()) {
                AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
                continue;
            }
            std::wstring text = it.shortcut.empty() ? it.text : it.text + L"\t" + it.shortcut;
            UINT flags = MF_STRING | (it.checked ? MF_CHECKED : 0) | (it.grayed ? MF_GRAYED : 0);
            if (!it.sub.empty()) {
                AppendMenuW(m, flags | MF_POPUP, (UINT_PTR)build(it.sub), text.c_str());  // freed with m
                continue;
            }
            ids.push_back(it.id);
            UINT cmd = (UINT)ids.size();
            AppendMenuW(m, flags, cmd, text.c_str());
            if (it.radio) {  // a dot, not a check mark
                MENUITEMINFOW mi{sizeof mi, MIIM_FTYPE};
                mi.fType = MFT_STRING | MFT_RADIOCHECK;
                SetMenuItemInfoW(m, cmd, FALSE, &mi);
            }
            if (it.bold) SetMenuDefaultItem(m, cmd, FALSE);
        }
        return m;
    };
    HMENU m = build(items);
    // At the icon; the mouse may not be there when the menu comes from the keyboard or IPC.
    NOTIFYICONIDENTIFIER id{sizeof id, owner_, TRAY_ID};
    RECT at;
    POINT pt;
    if (SUCCEEDED(Shell_NotifyIconGetRect(&id, &at)))
        pt = {at.left, at.top};
    else
        GetCursorPos(&pt);
    SetForegroundWindow(owner_);  // else the menu doesn't close when the user clicks elsewhere
    UINT pick = TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, owner_, nullptr);
    PostMessageW(owner_, WM_NULL, 0, 0);  // the documented fix for a menu that won't open twice
    DestroyMenu(m);
    if (pick && pick <= ids.size() && on_pick) on_pick(ids[pick - 1]);
}

bool Tray::handle(UINT msg, [[maybe_unused]] WPARAM wp, LPARAM lp) {
    if (msg == taskbar_created_) {
        add();
        return true;
    }
    if (msg != WM_TRAY) return false;
    switch (LOWORD(lp)) {
    case WM_LBUTTONDBLCLK:
    case NIN_KEYSELECT:  // Enter on the icon, from the keyboard (Win+B, arrows)
        if (on_open) on_open();
        break;
    case WM_CONTEXTMENU:  // right-click, or Shift+F10 / the menu key on the icon
        open_menu();
        break;
    }
    return true;
}

}  // namespace rty::app
