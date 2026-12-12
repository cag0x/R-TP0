/// @file
/// Implementation of rty/app/debug_window.h.
/// @ingroup app
#include "rty/app/debug_window.h"
#include "rty/app/app_icon.h"
#include "rty/core/utf8.h"
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <cstdio>
#include <cstdlib>
#include <set>

namespace rty::app {

static const UINT WM_LOG_FLUSH = WM_APP + 2;        ///< new log lines are waiting in pending_
static const UINT WM_PICKER_DONE = WM_APP + 3;      ///< wParam: OK pressed, lParam: picker id
static const UINT WM_OUTPUTS_REFRESH = WM_APP + 4;  ///< the router changed: refill the Outputs list
static const int FONT_COMBO_ID = 100;               ///< the font list's control id
static const int INT_EDIT_ID = 200;                 ///< + index into INT_FIELDS
static const int COLOR_BUTTON_ID = 300;             ///< + index into COLOR_FIELDS
static const int BOOL_CHECK_ID = 350;               ///< + index into BOOL_FIELDS
/// The Settings page's names for render::COLOR_FIELDS, also the picker's title.
static const wchar_t* const COLOR_LABELS[] = {L"Text color", L"Background color", L"Text border color",
                                              L"Background border color"};
static_assert(std::size(COLOR_LABELS) == std::size(rty::render::COLOR_FIELDS));
static const int LOG_TRIM_CHARS = 1'000'000;  ///< the Log page drops its oldest half past this size
/// The user's settings come first: Settings, Outputs, one tab per plugin page, then the technical Log, and About.
static const wchar_t* const TAB_NAMES[] = {L"Settings", L"Outputs", L"Log", L"About"};
static const int HEAD_TABS = 2;            ///< plugin pages go after these
static DebugWindow* s_instance = nullptr;  ///< the one window, for the logger's sink
static const DWORD DWMWA_DARK_MODE = 20;   ///< DWMWA_USE_IMMERSIVE_DARK_MODE; older MinGW headers lack the name

/// The Windows "Choose your app mode" setting: dark when AppsUseLightTheme is 0.
/// @return True if apps should be dark.
static bool system_prefers_dark() {
    DWORD light = 1, size = sizeof light;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light == 0;
}

/// EnumFontFamiliesExW's callback: collects the font names, without the vertical ('@') variants.
/// @param lf The font.
/// @param tm Its metrics, unused.
/// @param type Its type, unused.
/// @param fonts The std::set<std::wstring> to add to.
/// @return 1, to go on.
static int CALLBACK add_font(const LOGFONTW* lf, const TEXTMETRICW* tm, DWORD type, LPARAM fonts) {
    if (lf->lfFaceName[0] != L'@') ((std::set<std::wstring>*)fonts)->insert(lf->lfFaceName);  // '@': vertical variants
    return 1;
}

/// ASCII lower case.
/// @param s The text.
/// @return It in lower case.
static std::string lower(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

/// A tab's title.
/// @param tabs The tab control.
/// @param i The tab's index.
/// @return Its title, UTF-8.
static std::string tab_text(HWND tabs, int i) {
    wchar_t text[128] = L"";
    TCITEMW t{};
    t.mask = TCIF_TEXT;
    t.pszText = text;
    t.cchTextMax = 128;
    TabCtrl_GetItem(tabs, i, &t);
    return narrow(text);
}

DebugWindow::DebugWindow(HINSTANCE inst, render::Style& style, std::function<void()> on_style_changed,
                         const logging::Logger& parent)
    : log_("DebugWindow", parent), inst_(inst), style_(style), on_style_changed_(std::move(on_style_changed)) {
    INITCOMMONCONTROLSEX icc{sizeof icc,
                             ICC_TAB_CLASSES | ICC_UPDOWN_CLASS | ICC_STANDARD_CLASSES | ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&icc);

    WNDCLASSW wc{};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = wnd_proc;
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    wc.lpszClassName = L"rty-debug";
    RegisterClassW(&wc);
    wc.lpfnWndProc = page_proc;
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.lpszClassName = L"rty-debug-page";
    RegisterClassW(&wc);

    NONCLIENTMETRICSW ncm{};
    ncm.cbSize = sizeof ncm;
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
    ui_font_ = CreateFontIndirectW(&ncm.lfMessageFont);
    mono_font_ =
        CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Consolas");

    wnd_ = CreateWindowExW(0, L"rty-debug", L"R-TP0 debug", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 820, 620,
                           nullptr, nullptr, inst, this);
    set_app_icon(wnd_);
    tabs_ = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 0, 0, wnd_, nullptr,
                            inst, nullptr);
    SendMessageW(tabs_, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    for (int i = 0; i < (int)std::size(TAB_NAMES); ++i) {
        TCITEMW item{};
        item.mask = TCIF_TEXT;
        item.pszText = (LPWSTR)TAB_NAMES[i];
        TabCtrl_InsertItem(tabs_, i, &item);
    }
    // Pages are siblings of the tab control, on top of its display area, so their notifications reach wnd_proc.
    log_page_ = CreateWindowExW(0, L"rty-debug-page", L"", WS_CHILD, 0, 0, 0, 0, wnd_, nullptr, inst, nullptr);
    about_page_ = CreateWindowExW(0, L"rty-debug-page", L"", WS_CHILD, 0, 0, 0, 0, wnd_, nullptr, inst, nullptr);
    about_edit_ = CreateWindowExW(0, L"EDIT", L"",
                                  WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL, 0,
                                  0, 0, 0, about_page_, nullptr, inst, nullptr);
    SendMessageW(about_edit_, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    SendMessageW(about_edit_, EM_SETLIMITTEXT, 0, 0);
    settings_page_ = CreateWindowExW(0, L"rty-debug-page", L"", WS_CHILD, 0, 0, 0, 0, wnd_, nullptr, inst, nullptr);
    outputs_page_ = CreateWindowExW(0, L"rty-debug-page", L"", WS_CHILD, 0, 0, 0, 0, wnd_, nullptr, inst, nullptr);
    outputs_list_ =
        CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, 0,
                        0, 0, 0, outputs_page_, nullptr, inst, nullptr);
    SendMessageW(outputs_list_, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    ListView_SetExtendedListViewStyle(outputs_list_, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    const wchar_t* const columns[] = {L"Output", L"Version", L"Status"};
    const int widths[] = {220, 120, 300};
    for (int i = 0; i < 3; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = (LPWSTR)columns[i];
        col.cx = widths[i];
        ListView_InsertColumn(outputs_list_, i, &col);
    }

    log_edit_ = CreateWindowExW(
        0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
        0, 0, 0, 0, log_page_, nullptr, inst, nullptr);
    SendMessageW(log_edit_, WM_SETFONT, (WPARAM)mono_font_, FALSE);
    SendMessageW(log_edit_, EM_SETLIMITTEXT, 0, 0);  // 0: no 32 KB default limit

    SetWindowSubclass(tabs_, tab_proc, 0, (DWORD_PTR)this);
    SetWindowSubclass(outputs_list_, list_proc, 0, (DWORD_PTR)this);
    build_settings_page(inst);
    apply_theme();
    sync_settings();
    layout();
    show_page(0);

    s_instance = this;
    logging::set_sink(sink);
}

DebugWindow::~DebugWindow() {
    picker_.reset();
    logging::set_sink(nullptr);
    s_instance = nullptr;
    DestroyWindow(wnd_);
    DeleteObject(ui_font_);
    DeleteObject(bg_brush_);
    DeleteObject(field_brush_);
    DeleteObject(mono_font_);
}

void DebugWindow::build_settings_page(HINSTANCE inst) {
    const int label_w = 170, control_w = 260, row_h = 36, x0 = 16, y0 = 16;
    auto label = [&](const wchar_t* text, int row) {
        HWND h = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE, x0, y0 + row * row_h,
                                 label_w, 24, settings_page_, nullptr, inst, nullptr);
        SendMessageW(h, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    };

    label(L"Font", 0);
    font_combo_ =
        CreateWindowExW(0, WC_COMBOBOXW, L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, x0 + label_w, y0,
                        control_w, 400, settings_page_, (HMENU)(INT_PTR)FONT_COMBO_ID, inst, nullptr);
    SendMessageW(font_combo_, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    std::set<std::wstring> fonts;
    LOGFONTW query{};
    query.lfCharSet = DEFAULT_CHARSET;
    HDC dc = GetDC(nullptr);
    EnumFontFamiliesExW(dc, &query, add_font, (LPARAM)&fonts, 0);
    ReleaseDC(nullptr, dc);
    for (auto& f : fonts) SendMessageW(font_combo_, CB_ADDSTRING, 0, (LPARAM)f.c_str());

    const wchar_t* const labels[] = {L"Font size (pt)",        L"Line spacing (%)",       L"Paragraph spacing (px)",
                                     L"Sentences kept",        L"Linger (ms, 0 = never)", L"Text border width (px)",
                                     L"Background border (px)"};
    static_assert(std::size(labels) == std::size(render::INT_FIELDS));
    for (size_t i = 0; i < std::size(render::INT_FIELDS); ++i) {
        int row = (int)i + 1;
        label(labels[i], row);
        IntControl& c = ints_[i];
        c.field = &render::INT_FIELDS[i];
        c.edit =
            CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_NUMBER, x0 + label_w,
                            y0 + row * row_h, 90, 24, settings_page_, (HMENU)(INT_PTR)(INT_EDIT_ID + i), inst, nullptr);
        SendMessageW(c.edit, WM_SETFONT, (WPARAM)ui_font_, FALSE);
        c.spin =
            CreateWindowExW(0, UPDOWN_CLASSW, nullptr,
                            WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
                            0, 0, 0, 0, settings_page_, nullptr, inst, nullptr);
        SendMessageW(c.spin, UDM_SETBUDDY, (WPARAM)c.edit, 0);
        SendMessageW(c.spin, UDM_SETRANGE32, c.field->min, c.field->max);
    }

    for (size_t i = 0; i < std::size(render::COLOR_FIELDS); ++i) {
        int row = (int)(std::size(render::INT_FIELDS) + i) + 1;
        label(COLOR_LABELS[i], row);
        ColorControl& c = colors_[i];
        c.field = &render::COLOR_FIELDS[i];
        c.swatch = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW, x0 + label_w,
                                   y0 + row * row_h, 48, 24, settings_page_, nullptr, inst, nullptr);
        c.button = CreateWindowExW(0, L"BUTTON", L"Change\u2026", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                   x0 + label_w + 56, y0 + row * row_h, 90, 24, settings_page_,
                                   (HMENU)(INT_PTR)(COLOR_BUTTON_ID + i), inst, nullptr);
        SendMessageW(c.button, WM_SETFONT, (WPARAM)ui_font_, FALSE);
    }

    const wchar_t* const bool_labels[] = {L"Text border", L"Background border"};
    static_assert(std::size(bool_labels) == std::size(render::BOOL_FIELDS));
    for (size_t i = 0; i < std::size(render::BOOL_FIELDS); ++i) {
        int row = (int)(std::size(render::INT_FIELDS) + std::size(render::COLOR_FIELDS) + i) + 1;
        label(bool_labels[i], row);
        bools_[i].field = &render::BOOL_FIELDS[i];
        // No text on the box itself: themed checkboxes ignore the dark text color.
        bools_[i].check =
            CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x0 + label_w, y0 + row * row_h,
                            24, 24, settings_page_, (HMENU)(INT_PTR)(BOOL_CHECK_ID + i), inst, nullptr);
    }
}

void DebugWindow::sync_settings() {
    syncing_ = true;
    SendMessageW(font_combo_, CB_SETCURSEL,
                 SendMessageW(font_combo_, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)style_.font.c_str()), 0);
    for (auto& c : ints_) SetWindowTextW(c.edit, std::to_wstring(style_.*c.field->field).c_str());
    for (auto& c : colors_) InvalidateRect(c.swatch, nullptr, TRUE);
    for (auto& c : bools_) SendMessageW(c.check, BM_SETCHECK, style_.*c.field->field ? BST_CHECKED : BST_UNCHECKED, 0);
    syncing_ = false;
}

/// Opens our picker for c; one picker at a time, so an open one is cancelled first.
/// @param c The color control.
void DebugWindow::pick_color(ColorControl& c) {
    open_picker(
        COLOR_LABELS[&c - colors_], style_.*c.field->field,
        [this, &c](color::Rgba color) { apply_color(c, color, false); },  // live, while dragging
        [this, &c](bool ok) {
            std::string value = color::format(style_.*c.field->field);
            if (ok) LOG_INFO(log_, "style %s = %s", c.field->key, value.c_str());
            return std::string(c.field->key) + "=" + value;
        });
}

/// Opens the color picker. One picker at a time: an open one is cancelled first.
/// @param title The picker's title.
/// @param initial The color it starts at.
/// @param live Called with each color while the user picks.
/// @param done Called when it closes, with true for OK; returns the line to log and the IPC reply.
void DebugWindow::open_picker(const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
                              std::function<std::string(bool)> done) {
    if (picker_) {
        picker_->finish(false);
        picker_.reset();
        picker_done_(false);
    }
    int id = ++picker_id_;
    picker_done_ = std::move(done);
    picker_ = std::make_unique<ColorPicker>(
        inst_, wnd_, title, initial, theme(), std::move(live),
        [this, id](bool ok) { PostMessageW(wnd_, WM_PICKER_DONE, ok, id); }, log_);
}

void DebugWindow::add_plugin_page(const std::string& plugin, const plugins::SettingsPage& page) {
    plugin_pages_.push_back(std::make_unique<PluginPage>(
        inst_, wnd_, ui_font_, plugin, page,
        [this](const std::wstring& title, color::Rgba initial, std::function<void(color::Rgba)> live,
               std::function<std::string(bool)> done) { open_picker(title, initial, live, done); },
        log_));
    TCITEMW item{};
    item.mask = TCIF_TEXT;
    std::wstring title = widen(page.title);
    item.pszText = title.data();
    TabCtrl_InsertItem(tabs_, HEAD_TABS + (int)plugin_pages_.size() - 1, &item);  // before Log and About
    apply_theme();
    layout();
    show_page(TabCtrl_GetCurSel(tabs_));
    LOG_INFO(log_, "added the settings page \"%s\" of %s", page.title.c_str(), plugin.c_str());
}

void DebugWindow::clear_plugin_pages() {
    if (picker_) {  // it may be picking a plugin's color: its callbacks are about to go
        picker_->finish(false);
        picker_.reset();
    }
    bool on_plugin =
        TabCtrl_GetCurSel(tabs_) >= HEAD_TABS && TabCtrl_GetCurSel(tabs_) < HEAD_TABS + (int)plugin_pages_.size();
    while (TabCtrl_GetItemCount(tabs_) > (int)std::size(TAB_NAMES)) TabCtrl_DeleteItem(tabs_, HEAD_TABS);
    plugin_pages_.clear();
    if (on_plugin || TabCtrl_GetCurSel(tabs_) < 0) select_tab("settings");
}

void DebugWindow::set_outputs(outputs::Router* router) {
    outputs_ = router;
    refresh_outputs();
}

void DebugWindow::refresh_outputs() {
    syncing_ = true;  // checkbox changes made here aren't the user's
    ListView_DeleteAllItems(outputs_list_);
    for (size_t i = 0; outputs_ && i < outputs_->rows().size(); ++i) {
        const auto& row = outputs_->rows()[i];
        std::wstring name = widen(row.name), version = widen(row.version), status = widen(row.status);
        LVITEMW item{};
        item.mask = LVIF_TEXT;
        item.iItem = (int)i;
        item.pszText = name.data();
        ListView_InsertItem(outputs_list_, &item);
        ListView_SetItemText(outputs_list_, (int)i, 1, version.data());
        ListView_SetItemText(outputs_list_, (int)i, 2, status.data());
        ListView_SetCheckState(outputs_list_, (int)i, row.running);
    }
    syncing_ = false;
}

std::string DebugWindow::output_command(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string name = arg.substr(0, sp), state = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (!outputs_ || (state != "on" && state != "off")) return "err usage: output <name> on|off";
    for (size_t i = 0; i < outputs_->rows().size(); ++i) {
        if (outputs_->rows()[i].name != name) continue;
        ListView_SetCheckState(outputs_list_, (int)i, state == "on");  // notifies, as the user's click does
        const auto& row = outputs_->rows()[i];
        return std::string(row.running == (state == "on") ? "ok " : "err ") + name + " " + row.status;
    }
    return "err no output named " + name;
}

void DebugWindow::set_about(const std::wstring& text) { SetWindowTextW(about_edit_, text.c_str()); }

std::string DebugWindow::advanced(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string plugin = arg.substr(0, sp), on = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (!on.empty() && on != "on" && on != "off" && on != "bottom")
        return "err usage: advanced <plugin> [on|off|bottom]";
    for (auto& p : plugin_pages_) {
        if (p->plugin() != plugin) continue;
        if (!p->has_advanced()) return "err " + plugin + " has no advanced settings";
        if (on == "bottom")
            p->on_scroll(WM_VSCROLL, SB_BOTTOM);  // as if scrolled to the end
        else if (!on.empty())
            p->set_advanced(on == "on");
        return std::string("ok advanced=") + (p->advanced() ? "on" : "off");
    }
    return "err no settings page for plugin " + plugin;
}

bool DebugWindow::set_choices(const std::string& plugin, const std::string& key,
                              const std::vector<std::string>& choices) {
    for (auto& p : plugin_pages_)
        if (p->plugin() == plugin) return p->set_choices(key, choices);
    return false;
}

std::string DebugWindow::plugin_setting(const std::string& arg) {
    size_t sp = arg.find(' '), sp2 = sp == std::string::npos ? sp : arg.find(' ', sp + 1);
    if (sp == std::string::npos) return "err usage: plugin-setting <plugin> <key> [value]";
    std::string plugin = arg.substr(0, sp), key = arg.substr(sp + 1, sp2 - sp - 1);
    for (auto& p : plugin_pages_) {
        if (p->plugin() != plugin) continue;
        std::string value, why;
        if (!p->get(key, value)) return "err no field " + key;
        if (sp2 != std::string::npos && !p->set(key, arg.substr(sp2 + 1), why)) return "err " + key + " " + why;
        p->get(key, value);
        return "ok " + key + "=" + value;
    }
    return "err no settings page for plugin " + plugin;
}

std::string DebugWindow::plugin_field(const std::string& arg) {
    size_t sp = arg.find(' ');
    if (sp == std::string::npos) return "err usage: plugin-field <plugin> <key>";
    std::string plugin = arg.substr(0, sp), key = arg.substr(sp + 1);
    for (auto& p : plugin_pages_) {
        if (p->plugin() != plugin) continue;
        const plugins::Field* f = p->field(key);
        if (!f) return "err no field " + key;
        static const char* const TYPES[] = {"text", "int", "bool", "choice", "color", "hotkey", "folder", "file"};
        auto join = [](const std::vector<std::string>& v) {
            std::string out;
            for (auto& s : v) out += (out.empty() ? "" : ";") + s;
            return out;
        };
        return "ok type=" + std::string(TYPES[(int)f->type]) + " | label=" + f->label +
               " | description=" + f->description + " | group=" + f->group + " | unit=" + f->unit +
               " | style=" + (f->style == plugins::Field::Style::Slider ? "slider" : "number") +
               " | depends_on=" + f->depends_on + " | primary=" + (f->primary ? "1" : "0") +
               " | advanced=" + (f->advanced ? "1" : "0") + " | choices=" + join(f->choices) +
               " | labels=" + join(f->choice_labels) + " | filter=" + f->filter;
    }
    return "err no settings page for plugin " + plugin;
}

void DebugWindow::apply_color(ColorControl& c, color::Rgba color, bool announce) {
    style_.*c.field->field = color;
    InvalidateRect(c.swatch, nullptr, TRUE);
    if (announce) LOG_INFO(log_, "style %s = %s", c.field->key, color::format(color).c_str());
    on_style_changed_();
}

std::string DebugWindow::picker_command(const std::string& arg) {
    size_t sp = arg.find(' ');
    std::string verb = arg.substr(0, sp), rest = sp == std::string::npos ? "" : arg.substr(sp + 1);
    if (verb == "open") {
        for (auto& c : colors_) {
            if (rest != c.field->key) continue;
            pick_color(c);
            return "ok picker=" + rest;
        }
        std::string keys;
        for (auto& f : render::COLOR_FIELDS) keys += (keys.empty() ? "" : "|") + std::string(f.key);
        return "err usage: picker open <" + keys + ">";
    }
    if (!picker_) return "err no picker open";
    if (verb == "state") return "ok " + picker_->state();
    if (verb == "mode") {
        if (!rest.empty() && !picker_->set_mode(rest)) return "err usage: picker mode [hsv|hsl|rgb]";
        return "ok mode=" + picker_->mode();
    }
    if (verb == "type") {
        size_t sp2 = rest.find(' ');
        if (sp2 == std::string::npos || !picker_->type(rest.substr(0, sp2), rest.substr(sp2 + 1)))
            return "err usage: picker type <field of this mode|a|hex> <text>";
        return "ok " + picker_->state();
    }
    if (verb == "click") {
        int x, y;
        if (sscanf(rest.c_str(), "%d %d", &x, &y) != 2) return "err usage: picker click <x> <y>";
        picker_->click(x, y);
        return "ok " + picker_->state();
    }
    if (verb == "ok" || verb == "cancel") {
        picker_->finish(verb == "ok");
        picker_.reset();  // safe here: we're not inside the picker's window procedure
        return "ok " + picker_done_(verb == "ok");
    }
    return "err usage: picker open|mode|type|click|state|ok|cancel";
}

void DebugWindow::on_command(WORD code, HWND control) {
    if (syncing_) return;
    if (control == font_combo_ && code == CBN_SELCHANGE) {
        wchar_t name[LF_FACESIZE] = L"";
        int sel = (int)SendMessageW(font_combo_, CB_GETCURSEL, 0, 0);
        if (sel < 0 || SendMessageW(font_combo_, CB_GETLBTEXTLEN, sel, 0) >= LF_FACESIZE) return;
        SendMessageW(font_combo_, CB_GETLBTEXT, sel, (LPARAM)name);
        style_.font = name;
        LOG_INFO(log_, "style font = %s", narrow(style_.font).c_str());
        on_style_changed_();
        return;
    }
    for (auto& c : colors_)
        if (control == c.button && code == BN_CLICKED) return pick_color(c);
    for (auto& c : bools_) {
        if (control != c.check || code != BN_CLICKED) continue;
        style_.*c.field->field = SendMessageW(c.check, BM_GETCHECK, 0, 0) == BST_CHECKED;
        LOG_INFO(log_, "style %s = %s", c.field->key, style_.*c.field->field ? "true" : "false");
        return on_style_changed_();
    }
    for (auto& p : plugin_pages_)
        if (p->on_command(code, control)) return;
    if (code != EN_CHANGE) return;
    for (auto& c : ints_) {
        if (control != c.edit) continue;
        wchar_t text[16] = L"";
        GetWindowTextW(c.edit, text, 16);
        wchar_t* end;
        long v = wcstol(text, &end, 10);
        // Out of range or half-typed: wait for a valid number, keep the current style.
        if (*end || end == text || v < c.field->min || v > c.field->max) return;
        if (style_.*c.field->field == v) return;
        style_.*c.field->field = (int)v;
        LOG_INFO(log_, "style %s = %ld", c.field->key, v);
        on_style_changed_();
    }
}

bool DebugWindow::set_theme_mode(const std::string& mode) {
    if (mode != "system" && mode != "dark" && mode != "light") return false;
    theme_mode_ = mode;
    apply_theme();
    return true;
}

void DebugWindow::apply_theme() {
    dark_ = theme_mode_ == "dark" || (theme_mode_ == "system" && system_prefers_dark());
    // Windows 11 dark palette; light uses the system colors.
    text_rgb_ = dark_ ? RGB(255, 255, 255) : GetSysColor(COLOR_WINDOWTEXT);
    bg_rgb_ = dark_ ? RGB(32, 32, 32) : GetSysColor(COLOR_WINDOW);
    field_rgb_ = dark_ ? RGB(45, 45, 45) : GetSysColor(COLOR_WINDOW);
    DeleteObject(bg_brush_);
    DeleteObject(field_brush_);
    bg_brush_ = CreateSolidBrush(bg_rgb_);
    field_brush_ = CreateSolidBrush(field_rgb_);

    BOOL dark = dark_;
    DwmSetWindowAttribute(wnd_, DWMWA_DARK_MODE, &dark, sizeof dark);  // title bar
    // Windows' own dark variants of the control styles; nullptr puts back the default.
    const wchar_t* explorer = dark_ ? L"DarkMode_Explorer" : nullptr;
    const wchar_t* cfd = dark_ ? L"DarkMode_CFD" : nullptr;
    SetWindowTheme(log_edit_, explorer, nullptr);  // scrollbars
    SetWindowTheme(about_edit_, explorer, nullptr);
    SetWindowTheme(outputs_list_, explorer, nullptr);
    SetWindowTheme(ListView_GetHeader(outputs_list_), dark_ ? L"DarkMode_ItemsView" : nullptr, nullptr);
    ListView_SetBkColor(outputs_list_, bg_rgb_);
    ListView_SetTextBkColor(outputs_list_, bg_rgb_);
    ListView_SetTextColor(outputs_list_, text_rgb_);
    SetWindowTheme(font_combo_, cfd, nullptr);
    for (auto& c : ints_) {
        SetWindowTheme(c.edit, cfd, nullptr);
        SetWindowTheme(c.spin, explorer, nullptr);
    }
    for (auto& c : colors_) SetWindowTheme(c.button, explorer, nullptr);
    for (auto& c : bools_) SetWindowTheme(c.check, explorer, nullptr);
    for (auto& p : plugin_pages_) p->apply_theme(explorer, cfd);
    if (picker_) picker_->set_theme(theme());

    SetWindowPos(wnd_, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
    LOG_INFO(log_, "theme %s (mode %s)", dark_ ? "dark" : "light", theme_mode_.c_str());
}

LRESULT DebugWindow::color_control(HDC dc, bool field) {
    SetTextColor(dc, text_rgb_);
    SetBkColor(dc, field ? field_rgb_ : bg_rgb_);
    return (LRESULT)(field ? field_brush_ : bg_brush_);
}

/// The tab control has no dark style, so in dark mode it's drawn here: flat strip, selected tab raised.
/// @subclassproc
LRESULT CALLBACK DebugWindow::tab_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    auto* self = (DebugWindow*)ref;
    if (self->dark_ && msg == WM_ERASEBKGND) return 1;
    if (self->dark_ && msg == WM_PAINT) {
        self->paint_tabs();
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

/// The list's header reports its drawing to the list, not to us: its dark style keeps dark text unless set here.
/// @subclassproc
LRESULT CALLBACK DebugWindow::list_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    auto* self = (DebugWindow*)ref;
    if (msg == WM_NOTIFY && ((NMHDR*)lp)->code == NM_CUSTOMDRAW && self->dark_) {
        auto* draw = (NMCUSTOMDRAW*)lp;
        if (draw->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if (draw->dwDrawStage == CDDS_ITEMPREPAINT) {
            SetTextColor(draw->hdc, self->text_rgb_);
            return CDRF_DODEFAULT;
        }
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

void DebugWindow::paint_tabs() {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(tabs_, &ps);
    RECT rc;
    GetClientRect(tabs_, &rc);
    FillRect(dc, &rc, bg_brush_);
    HGDIOBJ old = SelectObject(dc, ui_font_);
    SetBkMode(dc, TRANSPARENT);
    int selected = TabCtrl_GetCurSel(tabs_);
    for (int i = 0; i < TabCtrl_GetItemCount(tabs_); ++i) {
        RECT item;
        TabCtrl_GetItemRect(tabs_, i, &item);
        if (i == selected) FillRect(dc, &item, field_brush_);
        SetTextColor(dc, i == selected ? text_rgb_ : RGB(170, 170, 170));
        DrawTextW(dc, widen(tab_text(tabs_, i)).c_str(), -1, &item, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(dc, old);
    EndPaint(tabs_, &ps);
}

void DebugWindow::layout() {
    RECT rc;
    GetClientRect(wnd_, &rc);
    MoveWindow(tabs_, 0, 0, rc.right, rc.bottom, TRUE);
    TabCtrl_AdjustRect(tabs_, FALSE, &rc);
    for (HWND page : pages()) SetWindowPos(page, HWND_TOP, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, 0);
    MoveWindow(log_edit_, 0, 0, rc.right - rc.left, rc.bottom - rc.top, TRUE);
    MoveWindow(about_edit_, 0, 0, rc.right - rc.left, rc.bottom - rc.top, TRUE);
    MoveWindow(outputs_list_, 0, 0, rc.right - rc.left, rc.bottom - rc.top, TRUE);
}

std::vector<HWND> DebugWindow::pages() const {
    std::vector<HWND> out{settings_page_, outputs_page_};
    for (auto& p : plugin_pages_) out.push_back(p->hwnd());
    out.push_back(log_page_);
    out.push_back(about_page_);
    return out;
}

void DebugWindow::show_page(int index) {
    auto all = pages();
    for (size_t i = 0; i < all.size(); ++i) ShowWindow(all[i], (int)i == index ? SW_SHOW : SW_HIDE);
}

void DebugWindow::set_visible(bool visible) {
    ShowWindow(wnd_, visible ? SW_SHOW : SW_HIDE);
    if (on_visible) on_visible(visible);
    if (visible) SetForegroundWindow(wnd_);  // allowed: we're handling our own hotkey or IPC
}

bool DebugWindow::visible() const { return IsWindowVisible(wnd_); }

bool DebugWindow::select_tab(const std::string& name) {
    int index = -1;
    for (int i = 0; i < TabCtrl_GetItemCount(tabs_); ++i)
        if (lower(tab_text(tabs_, i)) == lower(name)) index = i;
    if (index < 0) return false;
    TabCtrl_SetCurSel(tabs_, index);  // doesn't send TCN_SELCHANGE
    show_page(index);
    InvalidateRect(tabs_, nullptr, TRUE);  // our dark painting must show the new selection
    return true;
}

std::string DebugWindow::tab() const { return lower(tab_text(tabs_, TabCtrl_GetCurSel(tabs_))); }

/// Logger thread side: queue the line and wake the UI thread once per batch.
/// @param line The log line.
void DebugWindow::sink(const std::string& line) {
    DebugWindow* self = s_instance;
    if (!self) return;
    std::lock_guard<std::mutex> lock(self->pending_mutex_);
    if (self->pending_.empty()) PostMessageW(self->wnd_, WM_LOG_FLUSH, 0, 0);
    self->pending_ += line;
}

/// UI thread side: append the queued lines to the Log page.
void DebugWindow::flush_log() {
    std::string text;
    {
        std::lock_guard<std::mutex> lock(pending_mutex_);
        text.swap(pending_);
    }
    if (text.empty()) return;
    std::wstring w;
    for (wchar_t c : widen(text)) {
        if (c == L'\n') w += L'\r';  // the edit control needs \r\n
        w += c;
    }
    int len = GetWindowTextLengthW(log_edit_);
    if (len > LOG_TRIM_CHARS) {
        // shortcut: drops the oldest half, possibly mid-line; the full log is in run.log.
        SendMessageW(log_edit_, EM_SETSEL, 0, len / 2);
        SendMessageW(log_edit_, EM_REPLACESEL, FALSE, (LPARAM)L"");
        len = GetWindowTextLengthW(log_edit_);
    }
    SendMessageW(log_edit_, EM_SETSEL, len, len);
    SendMessageW(log_edit_, EM_REPLACESEL, FALSE, (LPARAM)w.c_str());
}

bool DebugWindow::log_contains(const std::string& text) {
    flush_log();  // IPC calls arrive as sent messages, ahead of the posted flush
    std::wstring all(GetWindowTextLengthW(log_edit_), L'\0');
    GetWindowTextW(log_edit_, all.data(), (int)all.size() + 1);
    return narrow(all).find(text) != std::string::npos;
}

bool DebugWindow::control_text(const std::string& key, std::string& out) const {
    HWND h = key == "font" ? font_combo_ : nullptr;
    for (auto& c : ints_)
        if (key == c.field->key) h = c.edit;
    for (auto& c : colors_) {
        if (key != c.field->key) continue;
        out = color::format(style_.*c.field->field);
        return true;
    }
    for (auto& c : bools_) {
        if (key != c.field->key) continue;
        out = SendMessageW(c.check, BM_GETCHECK, 0, 0) == BST_CHECKED ? "true" : "false";
        return true;
    }
    if (!h) return false;
    std::wstring text(GetWindowTextLengthW(h), L'\0');
    GetWindowTextW(h, text.data(), (int)text.size() + 1);
    out = narrow(text);
    return true;
}

bool DebugWindow::set_control_text(const std::string& key, const std::string& text) {
    if (key == "font") {
        int sel = (int)SendMessageW(font_combo_, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)widen(text).c_str());
        if (sel < 0) return false;
        SendMessageW(font_combo_, CB_SETCURSEL, sel, 0);
        on_command(CBN_SELCHANGE, font_combo_);  // CB_SETCURSEL doesn't notify, a user's pick does
        return true;
    }
    for (auto& c : ints_) {
        if (key != c.field->key) continue;
        SetWindowTextW(c.edit, widen(text).c_str());  // sends EN_CHANGE, as typing would
        return true;
    }
    for (auto& c : colors_) {
        color::Rgba color;
        if (key != c.field->key) continue;
        if (!color::parse(text, color)) return false;
        apply_color(c, color, true);  // what the picker does when the user clicks OK
        return true;
    }
    for (auto& c : bools_) {
        if (key != c.field->key) continue;
        if (text != "true" && text != "false") return false;
        SendMessageW(c.check, BM_SETCHECK, text == "true" ? BST_CHECKED : BST_UNCHECKED, 0);
        on_command(BN_CLICKED, c.check);  // BM_SETCHECK doesn't notify, a user's click does
        return true;
    }
    return false;
}

LRESULT CALLBACK DebugWindow::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        auto* self = (DebugWindow*)((CREATESTRUCTW*)lp)->lpCreateParams;
        self->wnd_ = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
    }
    auto* self = (DebugWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    return self ? self->handle(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

/// Pages pass their children's notifications up to the main window.
/// @wndproc
LRESULT CALLBACK DebugWindow::page_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND || msg == WM_NOTIFY || msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLOREDIT ||
        msg == WM_CTLCOLORLISTBOX || msg == WM_DRAWITEM)
        return SendMessageW(GetParent(hwnd), msg, wp, lp);
    if (auto* page = (PluginPage*)GetWindowLongPtrW(hwnd, GWLP_USERDATA)) {  // plugin pages scroll
        if (msg == WM_VSCROLL || msg == WM_MOUSEWHEEL) return page->on_scroll(msg, wp), 0;
        if (msg == WM_SIZE) return page->arrange(), 0;
    }
    if (msg == WM_ERASEBKGND && s_instance) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wp, &rc, s_instance->bg_brush_);
        return 1;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT DebugWindow::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_LOG_FLUSH:
        flush_log();
        return 0;
    case WM_OUTPUTS_REFRESH:
        refresh_outputs();
        return 0;
    case WM_PICKER_DONE:  // posted by the picker's own buttons; IPC ok/cancel already closed it
        if ((int)lp != picker_id_ || !picker_) return 0;
        picker_.reset();
        picker_done_(wp);
        return 0;
    case WM_DRAWITEM: {  // the color swatches
        auto* d = (DRAWITEMSTRUCT*)lp;
        for (auto& c : colors_)
            if (d->hwndItem == c.swatch) paint_swatch(d->hDC, d->rcItem, style_.*c.field->field, theme());
        for (auto& p : plugin_pages_)
            if (p->draw_item(*d, theme())) break;
        return TRUE;
    }
    case WM_SIZE:
        if (tabs_) layout();
        return 0;
    case WM_NOTIFY:
        if (((NMHDR*)lp)->hwndFrom == outputs_list_ && ((NMHDR*)lp)->code == LVN_ITEMCHANGED) {
            auto* change = (NMLISTVIEW*)lp;
            bool check_changed =
                (change->uChanged & LVIF_STATE) && ((change->uNewState ^ change->uOldState) & LVIS_STATEIMAGEMASK);
            if (syncing_ || !outputs_ || !check_changed || change->iItem < 0 ||
                change->iItem >= (int)outputs_->rows().size())
                return 0;
            bool on = ListView_GetCheckState(outputs_list_, change->iItem);
            outputs_->set_enabled(outputs_->rows()[change->iItem].name, on);
            PostMessageW(wnd_, WM_OUTPUTS_REFRESH, 0, 0);  // not now: we're inside the list's notification
            return 0;
        }
        if (((NMHDR*)lp)->hwndFrom == tabs_ && ((NMHDR*)lp)->code == TCN_SELCHANGE) {
            show_page(TabCtrl_GetCurSel(tabs_));
            InvalidateRect(tabs_, nullptr, TRUE);
        }
        return 0;
    case WM_COMMAND:
        on_command(HIWORD(wp), (HWND)lp);
        return 0;
    case WM_CTLCOLORSTATIC:  // labels and the read-only log: page background
        return color_control((HDC)wp, false);
    case WM_CTLCOLOREDIT:     // number inputs
    case WM_CTLCOLORLISTBOX:  // the font list when it drops down
        return color_control((HDC)wp, true);
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(wnd_, &rc);
        FillRect((HDC)wp, &rc, bg_brush_);
        return 1;
    }
    case WM_SETTINGCHANGE:  // the user switched the Windows app theme
        if (lp && wcscmp((const wchar_t*)lp, L"ImmersiveColorSet") == 0 && theme_mode_ == "system") apply_theme();
        return 0;
    case WM_CLOSE:
        set_visible(false);
        return 0;
    }
    return DefWindowProcW(wnd_, msg, wp, lp);
}

}  // namespace rty::app
