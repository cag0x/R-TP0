/// @file
/// Implementation of rty/app/first_run.h.
/// @ingroup app
#include "rty/app/first_run.h"
#include <utility>
#include "rty/app/app_icon.h"
#include "rty/core/utf8.h"

namespace rty::app {

namespace {

const int CLIENT_W = 720;  ///< the window's client width at 100 % (the design's dialog)
const int CLIENT_H = 640;  ///< its client height
const int MARGIN = 40;     ///< left and right of the content
const int FOOTER = 64;     ///< the footer's height
const int BODY_TOP = 150;  ///< where a step's controls start
/// The footer buttons' ids.
enum {
    ID_SKIP = 1,  ///< Skip setup
    ID_BACK,      ///< Back
    ID_NEXT,      ///< Next, Get started, Finish
};

/// A text's width in a font.
/// @param font The font.
/// @param text The text.
/// @return The width in pixels.
int width_of(HFONT font, const std::wstring& text) {
    HDC dc = GetDC(nullptr);
    HGDIOBJ old = SelectObject(dc, font);
    SIZE s{};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &s);
    SelectObject(dc, old);
    ReleaseDC(nullptr, dc);
    return s.cx;
}

/// A shortcut's keys: "Ctrl+Alt+L" -> Ctrl, Alt, L.
/// @param keys The shortcut.
/// @return The keys.
std::vector<std::wstring> key_names(const std::string& keys) {
    std::vector<std::wstring> out;
    size_t start = 0;
    while (start <= keys.size() && !keys.empty()) {
        size_t plus = keys.find('+', start + 1);  // "Ctrl++" names the plus key
        out.push_back(widen(keys.substr(start, plus == std::string::npos ? std::string::npos : plus - start)));
        if (plus == std::string::npos) break;
        start = plus + 1;
    }
    return out;
}

}  // namespace

FirstRun::FirstRun(HINSTANCE inst, const Fonts& fonts, const Palette& palette, FirstRunHooks hooks)
    : inst_(inst), fonts_(fonts), palette_(palette), hooks_(std::move(hooks)) {
    WNDCLASSW wc{};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = wnd_proc;
    wc.lpszClassName = L"rty-first-run";
    RegisterClassW(&wc);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    RECT r{0, 0, px(CLIENT_W), px(CLIENT_H)};
    AdjustWindowRectEx(&r, style, FALSE, WS_EX_CONTROLPARENT);
    wnd_ = CreateWindowExW(WS_EX_CONTROLPARENT, L"rty-first-run", L"Set up R-TP0", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, this);
    set_app_icon(wnd_);
    auto button = [&](int id, const wchar_t* text) {
        HWND b = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 0, 0,
                                 wnd_, (HMENU)(INT_PTR)id, inst, nullptr);
        SendMessageW(b, WM_SETFONT, (WPARAM)fonts_.text, FALSE);
        return b;
    };
    skip_ = button(ID_SKIP, L"Skip setup");
    back_ = button(ID_BACK, L"Back");
    next_ = button(ID_NEXT, L"Next");
    // The steps there are so far; the others come with their data (setups, sources, languages, models).
    steps_ = {WELCOME, TRY};
    set_palette(palette);
}

FirstRun::~FirstRun() {
    page_.reset();
    DestroyWindow(wnd_);
}

void FirstRun::show() {
    go(WELCOME);
    // Centered on the screen the cursor is on.
    MONITORINFO mi{sizeof mi};
    POINT pt;
    GetCursorPos(&pt);
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &mi);
    RECT w;
    GetWindowRect(wnd_, &w);
    int ww = w.right - w.left, wh = w.bottom - w.top;
    SetWindowPos(wnd_, nullptr, (mi.rcWork.left + mi.rcWork.right - ww) / 2,
                 (mi.rcWork.top + mi.rcWork.bottom - wh) / 2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    ShowWindow(wnd_, SW_SHOW);
    SetForegroundWindow(wnd_);
    keyboard_ = false;
    SetFocus(next_);
}

void FirstRun::set_palette(const Palette& palette) {
    palette_ = palette;
    style_frame(wnd_, palette_);
    if (page_) page_->set_palette(palette_);
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

void FirstRun::listening_changed() {
    if (!start_) return;
    SetWindowTextW(start_, hooks_.listening && hooks_.listening() ? L"Stop" : L"Start");
    InvalidateRect(start_, nullptr, TRUE);
}

bool FirstRun::translate(MSG& msg) {
    if (!visible() || (msg.hwnd != wnd_ && !IsChild(wnd_, msg.hwnd))) return false;
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {  // as ×: skip
        close(true);
        return true;
    }
    if (msg.message == WM_KEYDOWN && !keyboard_) {  // the focus ring from now on, as in Windows' own dialogs
        keyboard_ = true;
        for (HWND b : {skip_, back_, next_}) InvalidateRect(b, nullptr, FALSE);
    }
    return IsDialogMessageW(wnd_, &msg) != FALSE;
}

FirstRun::Step FirstRun::neighbour(bool ahead) const {
    for (size_t i = 0; i < steps_.size(); ++i)
        if (steps_[i] == step_) {
            if (ahead) return i + 1 < steps_.size() ? steps_[i + 1] : step_;
            return i > 0 ? steps_[i - 1] : step_;
        }
    return step_;
}

void FirstRun::go(Step step) {
    step_ = step;
    page_.reset();
    start_ = nullptr;
    after_.clear();
    switch (step) {
    case WELCOME:
        title_ = L"Subtitles for everything you hear";
        text_ =
            L"R-TP0 listens to the sound on your PC and shows what's said as subtitles at the bottom of the "
            L"screen, translated to English if you like. It works in games, videos and calls, and everything "
            L"stays on your PC.";
        after_ =
            L"Setting up takes a few minutes. Know your way around already? Skip it: we use the defaults, "
            L"and you can run it later from About and help.";
        break;
    case TRY:
        title_ = L"Try it";
        text_ = L"Press Start and play a video with speech. Subtitles appear at the bottom of your screen.";
        build_try();
        break;
    default:
        break;
    }
    bool last = step_ == steps_.back();
    SetWindowTextW(next_, step == WELCOME ? L"Get started" : last ? L"Finish" : L"Next");
    ShowWindow(back_, step == WELCOME ? SW_HIDE : SW_SHOW);
    ShowWindow(skip_, last ? SW_HIDE : SW_SHOW);
    layout();
    InvalidateRect(wnd_, nullptr, TRUE);
}

void FirstRun::build_try() {
    page_ = std::make_unique<Page>(inst_, wnd_, fonts_, palette_);
    page_->group(L"");
    Page::RowId ready = page_->row(L"Ready", hooks_.summary ? hooks_.summary() : L"");
    start_ = page_->add_button(
        ready, L"Start",
        [this] {
            if (hooks_.toggle_listening) hooks_.toggle_listening();
            listening_changed();
        },
        true);
    listening_changed();
    page_->group(L"Good to know");
    std::vector<std::wstring> keys = key_names(hooks_.listen_keys ? hooks_.listen_keys() : "");
    if (!keys.empty()) {
        int w = 0;
        for (auto& k : keys) w += width_of(fonts_.small, k) + px(16) + px(6);
        Page::RowId row = page_->row(L"Start and stop anywhere, also in games", L"");
        std::wstring name;
        for (auto& k : keys) name += (name.empty() ? L"" : L" ") + k;
        page_->add_drawn(row, MulDiv(w, 100, px(100)), name, [this, keys](HDC dc, const RECT& r, const Palette& p) {
            HGDIOBJ font = SelectObject(dc, fonts_.small);
            HPEN pen = CreatePen(PS_SOLID, 1, p.border);
            HBRUSH fill = CreateSolidBrush(p.field);
            HGDIOBJ old_pen = SelectObject(dc, pen), old_brush = SelectObject(dc, fill);
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, p.text);
            int total = 0;
            for (auto& k : keys) total += width_of(fonts_.small, k) + px(16) + px(6);
            int x = r.right - total + px(6), h = px(26), y = (r.top + r.bottom - h) / 2;
            for (auto& k : keys) {
                RECT chip{x, y, x + width_of(fonts_.small, k) + px(16), y + h};
                RoundRect(dc, chip.left, chip.top, chip.right, chip.bottom, px(6), px(6));
                DrawTextW(dc, k.c_str(), -1, &chip, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                x = chip.right + px(6);
            }
            SelectObject(dc, old_pen);
            SelectObject(dc, old_brush);
            SelectObject(dc, font);
            DeleteObject(pen);
            DeleteObject(fill);
        });
    }
    Page::RowId find = page_->row(L"Find R-TP0 again",
                                  L"Its icon sits in the corner of the taskbar, next to the "
                                  L"clock. Double-click it to open the settings.");
    page_->add_drawn(find, 24, L"The R-TP0 icon", [this](HDC dc, const RECT& r, const Palette&) {
        int s = px(20);
        HICON icon = (HICON)SendMessageW(wnd_, WM_GETICON, ICON_SMALL, 0);
        if (icon) DrawIconEx(dc, r.right - s, (r.top + r.bottom - s) / 2, icon, s, s, 0, nullptr, DI_NORMAL);
    });
    page_->arrange();
    ShowWindow(page_->hwnd(), SW_SHOW);
}

void FirstRun::close(bool skipped) {
    ShowWindow(wnd_, SW_HIDE);
    page_.reset();  // a step's meters and captures stop with its page
    start_ = nullptr;
    if (hooks_.done) hooks_.done(skipped);
}

RECT FirstRun::body() const {
    RECT rc;
    GetClientRect(wnd_, &rc);
    return {px(MARGIN), px(BODY_TOP), rc.right - px(MARGIN), rc.bottom - px(FOOTER) - px(8)};
}

void FirstRun::layout() {
    RECT rc;
    GetClientRect(wnd_, &rc);
    if (page_) {
        // The cards start at the page's left edge, under the title. The page keeps 24 px on its right for the scroll
        // bar (the kit's RIGHT_GAP): here that goes into the margin, so the cards end with the strip.
        RECT b = body();
        MoveWindow(page_->hwnd(), b.left, b.top, b.right - b.left + px(24), b.bottom - b.top, TRUE);
        page_->arrange();
    }
    int y = rc.bottom - px(FOOTER) + (px(FOOTER) - px(32)) / 2, right = rc.right - px(MARGIN);
    int next_w = std::max(px(96), width_of(fonts_.text, L"Get started") + px(32));
    MoveWindow(next_, right - next_w, y, next_w, px(32), TRUE);
    MoveWindow(back_, right - next_w - px(12) - px(80), y, px(80), px(32), TRUE);
    MoveWindow(skip_, px(MARGIN) - px(12), y, width_of(fonts_.text, L"Skip setup") + px(24), px(32), TRUE);
}

void FirstRun::paint_welcome(HDC dc, const RECT& r) {
    HBITMAP bmp = hooks_.scene ? hooks_.scene(r.right - r.left, r.bottom - r.top) : nullptr;
    if (!bmp) return;
    HDC mem = CreateCompatibleDC(dc);
    HGDIOBJ old = SelectObject(mem, bmp);
    BitBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteDC(mem);
    DeleteObject(bmp);
}

void FirstRun::paint(HDC dc) {
    RECT rc;
    GetClientRect(wnd_, &rc);
    HBRUSH bg = CreateSolidBrush(palette_.bg), surface = CreateSolidBrush(palette_.surface);
    HBRUSH accent = CreateSolidBrush(palette_.accent), border = CreateSolidBrush(palette_.border);
    FillRect(dc, &rc, bg);
    SetBkMode(dc, TRANSPARENT);
    // The progress strip: one segment per step of the design, the ones done and the current in the accent color.
    int left = px(MARGIN), width = rc.right - 2 * px(MARGIN), gap = px(6), n = TRY;
    for (int i = 0; i < n; ++i) {
        RECT seg{left + i * (width + gap) / n, px(16), left + (i + 1) * (width + gap) / n - gap, px(16) + px(3)};
        FillRect(dc, &seg, i < (int)step_ ? accent : border);
    }
    HGDIOBJ old = SelectObject(dc, fonts_.title);
    SetTextColor(dc, palette_.text);
    RECT title{px(MARGIN), px(36), rc.right - px(MARGIN), px(84)};
    DrawTextW(dc, title_.c_str(), -1, &title, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(dc, fonts_.text);
    SetTextColor(dc, palette_.muted);
    RECT text{px(MARGIN), px(92), rc.right - px(MARGIN), px(BODY_TOP) - px(8)};
    DrawTextW(dc, text_.c_str(), -1, &text, DT_WORDBREAK | DT_NOPREFIX);
    if (step_ == WELCOME) {
        RECT b = body();
        RECT scene{b.left, b.top, b.right, b.top + px(200)};
        paint_welcome(dc, scene);
        SelectObject(dc, fonts_.text);
        SetTextColor(dc, palette_.muted);
        RECT after{b.left, scene.bottom + px(20), b.right, b.bottom};
        DrawTextW(dc, after_.c_str(), -1, &after, DT_WORDBREAK | DT_NOPREFIX);
    }
    SelectObject(dc, old);
    RECT footer{0, rc.bottom - px(FOOTER), rc.right, rc.bottom};
    FillRect(dc, &footer, surface);
    RECT line{0, footer.top, rc.right, footer.top + 1};
    FillRect(dc, &line, border);
    for (HBRUSH b : {bg, surface, accent, border}) DeleteObject(b);
}

void FirstRun::draw_button(const DRAWITEMSTRUCT& d) {
    wchar_t text[64] = L"";
    GetWindowTextW(d.hwndItem, text, 64);
    RECT r = d.rcItem;
    bool accent = d.CtlID == ID_NEXT, link = d.CtlID == ID_SKIP, pressed = (d.itemState & ODS_SELECTED) != 0;
    HBRUSH back = CreateSolidBrush(palette_.surface);
    FillRect(d.hDC, &r, back);
    DeleteObject(back);
    if (!link) {
        HBRUSH fill = CreateSolidBrush(accent ? palette_.accent : palette_.field);
        HPEN pen = CreatePen(PS_SOLID, 1, accent ? palette_.accent : palette_.border);
        HGDIOBJ ob = SelectObject(d.hDC, fill), op = SelectObject(d.hDC, pen);
        RoundRect(d.hDC, r.left, r.top, r.right, r.bottom, px(8), px(8));
        SelectObject(d.hDC, ob);
        SelectObject(d.hDC, op);
        DeleteObject(fill);
        DeleteObject(pen);
    }
    if (pressed) OffsetRect(&r, 0, 1);
    SetBkMode(d.hDC, TRANSPARENT);
    SetTextColor(d.hDC, accent ? palette_.accent_text : link ? palette_.accent : palette_.text);
    HGDIOBJ old = SelectObject(d.hDC, fonts_.text);
    DrawTextW(d.hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(d.hDC, old);
    if ((d.itemState & ODS_FOCUS) && keyboard_) {  // only after keyboard use
        HPEN pen = CreatePen(PS_SOLID, px(2), palette_.focus);
        HGDIOBJ op = SelectObject(d.hDC, pen), ob = SelectObject(d.hDC, GetStockObject(NULL_BRUSH));
        RoundRect(d.hDC, d.rcItem.left + 1, d.rcItem.top + 1, d.rcItem.right - 1, d.rcItem.bottom - 1, px(8), px(8));
        SelectObject(d.hDC, op);
        SelectObject(d.hDC, ob);
        DeleteObject(pen);
    }
}

std::string FirstRun::command(const std::string& arg) {
    if (arg == "show")
        show();
    else if (arg == "next" || arg == "back" || arg == "skip") {
        if (!visible()) return "err the first run isn't shown";
        if (arg == "skip") {
            if (step_ == steps_.back()) return "err no Skip setup on the last step";
            close(true);
        } else if (arg == "back" && step_ != WELCOME) {
            go(neighbour(false));
        } else if (arg == "next") {
            if (step_ == steps_.back())
                close(false);
            else
                go(neighbour(true));
        }
    } else if (!arg.empty() && arg != "state")
        return "err usage: firstrun [state | show | next | back | skip]";
    std::string out = std::string("ok visible=") + (visible() ? "1" : "0") + " step=" + std::to_string((int)step_) +
                      "/6 title=" + narrow(title_);
    std::string buttons;
    for (HWND b : {skip_, back_, next_}) {
        wchar_t text[64] = L"";
        GetWindowTextW(b, text, 64);
        if (IsWindowVisible(b)) buttons += (buttons.empty() ? "" : ",") + narrow(text);
    }
    out += " | buttons=" + buttons;
    if (step_ == TRY && hooks_.summary) out += " | summary=" + narrow(hooks_.summary());
    if (page_)
        for (auto& row : page_->describe()) out += " | " + row;
    return out;
}

LRESULT CALLBACK FirstRun::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    auto* self = (FirstRun*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!self || !self->wnd_) return DefWindowProcW(hwnd, msg, wp, lp);
    return self->handle(msg, wp, lp);
}

LRESULT FirstRun::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;  // WM_PAINT fills it all
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(wnd_, &ps);
        paint(dc);
        EndPaint(wnd_, &ps);
        return 0;
    }
    case WM_CTLCOLORBTN: {  // the owner-drawn buttons' corners
        static HBRUSH brush = nullptr;
        if (brush) DeleteObject(brush);
        brush = CreateSolidBrush(palette_.surface);
        return (LRESULT)brush;
    }
    case WM_DRAWITEM:
        draw_button(*(DRAWITEMSTRUCT*)lp);
        return TRUE;
    case WM_COMMAND:
        if (HIWORD(wp) == BN_CLICKED) {
            if (LOWORD(wp) == ID_SKIP) command("skip");
            if (LOWORD(wp) == ID_BACK) command("back");
            if (LOWORD(wp) == ID_NEXT) command("next");
            return 0;
        }
        break;
    case WM_CLOSE:  // ×: skip
        close(true);
        return 0;
    }
    return DefWindowProcW(wnd_, msg, wp, lp);
}

}  // namespace rty::app
