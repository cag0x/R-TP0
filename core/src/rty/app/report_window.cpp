#include "rty/app/report_window.h"

#include <shellapi.h>
#include "rty/app/app_icon.h"
#include "rty/app/report.h"
#include "rty/app/shell.h"
#include "rty/core/utf8.h"

namespace rty::app {

namespace {

/// The window's client width at 100 %.
constexpr int CLIENT_W = 560;
/// The space around the page at 100 %.
constexpr int MARGIN = 20;

/// The note on top (greta, then Ada and Ben): where the report goes and what it never holds; then, as its own
/// paragraph so it isn't lost at the end, the way without an account.
const wchar_t NOTE[] =
    L"Your report goes to GitHub, where anyone can read it. It never includes what was said, your files or your "
    L"devices' names.\n\nPosting needs a free GitHub account. No account? Press Copy the report and give it to "
    L"someone who has one.";
/// The line under the buttons after Copy the report (Ada, Ben): who can post it, since there's no email or form.
const wchar_t COPIED[] =
    L"Copied. Anyone with a GitHub account can post it for you, a friend for example. Read it first: it's what you "
    L"see above.";
/// The line under the buttons when the link can't hold it all: GitHub's form gets only the start.
const wchar_t TOO_LONG[] =
    L"Your report is too long for GitHub to receive all at once: only the beginning arrives. Press Copy the report, "
    L"then on GitHub replace the text under \"What happened\" with it.";
/// It after Copy the report, still too long ("What happened" is the bug form's field, .github/ISSUE_TEMPLATE/bug.yml).
const wchar_t COPIED_ALL[] =
    L"Copied, all of it. Now press Continue on GitHub and replace the text under \"What happened\" with it.";

/// Copy details' head (the app, Windows, the graphics card) as one line: "R-TP0 0.1.0, Windows 11 24H2, RTX 5070".
/// @param details Copy details' text.
/// @return The line.
std::wstring head_line(const std::string& details) {
    std::wstring out;
    size_t at = 0;
    while (at < details.size()) {
        size_t end = details.find('\n', at);
        if (end == std::string::npos) end = details.size();
        std::string line = details.substr(at, end - at);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) break;  // the head ends at the first blank line
        const std::string gpu = "Graphics card: ";
        if (line.rfind(gpu, 0) == 0) line = line.substr(gpu.size());
        out += (out.empty() ? L"" : L", ") + widen(line);
        at = end + 1;
    }
    return out;
}

}  // namespace

ReportWindow::ReportWindow(HINSTANCE inst, const Fonts& fonts, const Palette& palette, Setup setup)
    : inst_(inst), fonts_(fonts), palette_(palette), setup_(std::move(setup)) {
    WNDCLASSW wc{};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpfnWndProc = wnd_proc;
    wc.lpszClassName = L"rty-report";
    RegisterClassW(&wc);
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN;
    wnd_ = CreateWindowExW(WS_EX_CONTROLPARENT, L"rty-report", L"Report a problem", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           100, 100, nullptr, nullptr, inst, this);
    set_app_icon(wnd_);
    set_palette(palette);
}

ReportWindow::~ReportWindow() {
    page_.reset();
    DestroyWindow(wnd_);
}

void ReportWindow::build() {
    page_.reset();
    text_.clear();
    page_ = std::make_unique<Page>(inst_, wnd_, fonts_, palette_);
    Page& p = *page_;
    p.group(L"");
    Page::RowId what = p.row(L"What went wrong?", L"");
    what_ = p.add_edit(
        what, 0, false, L"",
        [this](const std::wstring& text) {
            text_ = text;
            copied_ = false;
            update();
        },
        3, L"For example: the subtitles stopped after I changed the sound device.");

    p.group(L"");
    // Folded: a line saying what it holds. Open: exactly what goes into the Details field, to check (greta).
    std::string details = setup_.details ? setup_.details() : "";
    Page::RowId sent_row = p.row(L"What's sent with it", head_line(details) + L", plugins, settings");
    expander_ = p.add_expander(sent_row);
    std::wstring shown;  // an edit box wants CR LF
    for (wchar_t ch : widen(sent())) {
        if (ch == L'\r') continue;
        if (ch == L'\n') shown += L'\r';
        shown += ch;
    }
    HWND box = p.add_edit(p.row(L"", L"", sent_row), 0, false, shown, nullptr, 8);
    p.set_read_only(box);
    SendMessageW(box, WM_SETFONT, (WPARAM)fonts_.small, FALSE);

    p.info(Page::Info::Message, NOTE);

    p.group(L"", false, true);  // the dialog's buttons, on the background
    Page::RowId buttons = p.row(L"", L"");
    copy_ = p.add_button(buttons, L"Copy the report", [this] { copy(); });  // first in Tab order, apart at the left
    p.to_left(copy_);
    p.add_button(buttons, L"Cancel", [this] { close(); });  // laid out right to left: Continue at the right
    continue_ = p.add_button(buttons, L"Continue on GitHub", [this] { go(); }, true, true);
    status_ = p.row(L"", L"");
    page_->show_row(status_, false);
    status_text_.clear();
    copied_ = false;
    update();
    p.height_changed = [this](int h) { fit(h); };
}

void ReportWindow::fit(int content) {
    const int m = px(MARGIN);
    RECT r{0, 0, px(CLIENT_W), content + 2 * m};
    AdjustWindowRectExForDpi(&r, (DWORD)GetWindowLongW(wnd_, GWL_STYLE), FALSE, WS_EX_CONTROLPARENT,
                             GetDpiForWindow(wnd_));
    SetWindowPos(wnd_, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void ReportWindow::show(HWND owner) {
    SetWindowLongPtrW(wnd_, GWLP_HWNDPARENT, (LONG_PTR)owner);  // above the settings window, not the game
    build();
    RECT c;
    GetClientRect(wnd_, &c);
    const int m = px(MARGIN);
    SetWindowPos(page_->hwnd(), nullptr, m, m, px(CLIENT_W) - 2 * m, 4000, SWP_NOZORDER);
    ShowWindow(page_->hwnd(), SW_SHOW);  // the kit makes pages hidden
    page_->arrange();
    fit(page_->content_height());
    // Centered on the owner, else on the screen the cursor is on.
    RECT area;
    if (owner && IsWindowVisible(owner)) {
        GetWindowRect(owner, &area);
    } else {
        MONITORINFO mi{sizeof mi};
        POINT pt;
        GetCursorPos(&pt);
        GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &mi);
        area = mi.rcWork;
    }
    RECT w;
    GetWindowRect(wnd_, &w);
    int ww = w.right - w.left, wh = w.bottom - w.top;
    SetWindowPos(wnd_, nullptr, (area.left + area.right - ww) / 2, (area.top + area.bottom - wh) / 2, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER);
    ShowWindow(wnd_, SW_SHOW);
    SetForegroundWindow(wnd_);
    SetFocus(what_);
}

void ReportWindow::close() {
    ShowWindow(wnd_, SW_HIDE);
    if (HWND owner = GetWindow(wnd_, GW_OWNER)) SetForegroundWindow(owner);
}

void ReportWindow::set_palette(const Palette& palette) {
    palette_ = palette;
    style_frame(wnd_, palette_);
    if (page_) page_->set_palette(palette_);
    RedrawWindow(wnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

bool ReportWindow::translate(MSG& msg) {
    if (!visible() || (msg.hwnd != wnd_ && !IsChild(wnd_, msg.hwnd))) return false;
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
        close();
        return true;
    }
    return enter_presses(msg) || IsDialogMessageW(wnd_, &msg);
}

void ReportWindow::set_what(const std::wstring& text) {
    if (!what_) return;
    SetWindowTextW(what_, text.c_str());
    text_ = text;  // a multi-line edit sends no EN_CHANGE for WM_SETTEXT
    copied_ = false;
    update();
}

void ReportWindow::update() {
    if (!page_) return;
    EnableWindow(continue_, can_continue());
    EnableWindow(copy_, can_continue());
    bool too_long = can_continue() && report::cut(setup_.version, narrow(text_), sent());
    const wchar_t* line = copied_ ? (too_long ? COPIED_ALL : COPIED) : too_long ? TOO_LONG : L"";
    if (status_text_ == line) return;
    status_text_ = line;
    page_->set_label(status_, line);
    page_->show_row(status_, *line != 0);
    if (*line) announce(page_->label_of(status_));  // role=status: Narrator reads it, the focus stays
}

bool ReportWindow::copy() {
    if (!can_continue() || !copy_to_clipboard(wnd_, widen(report::text(narrow(text_), sent())))) return false;
    copied_ = true;
    update();
    return true;
}

void ReportWindow::expand(bool open) {
    if (page_ && expander_ && page_->is_open(expander_) != open) SendMessageW(expander_, BM_CLICK, 0, 0);
}

bool ReportWindow::can_continue() const { return text_.find_first_not_of(L" \t\r\n") != std::wstring::npos; }

std::string ReportWindow::sent() const {
    std::wstring warning = setup_.warning ? setup_.warning() : L"";
    std::string details = setup_.details ? setup_.details() : "";
    return warning.empty() ? details : "The last warning: " + narrow(warning) + "\n\n" + details;
}

std::string ReportWindow::url() const { return report::url(setup_.version, narrow(text_), sent()); }

void ReportWindow::go() {
    if (!can_continue()) return;
    ShellExecuteW(nullptr, L"open", widen(url()).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    close();
}

LRESULT CALLBACK ReportWindow::wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    auto* self = (ReportWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    return self && self->wnd_ ? self->handle(msg, wp, lp) : DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT ReportWindow::handle(UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND: {
        RECT r;
        GetClientRect(wnd_, &r);
        HBRUSH bg = CreateSolidBrush(palette_.bg);
        FillRect((HDC)wp, &r, bg);
        DeleteObject(bg);
        return 1;
    }
    case WM_SIZE:
        if (page_) {
            const int m = px(MARGIN);
            SetWindowPos(page_->hwnd(), nullptr, m, m, LOWORD(lp) - 2 * m, HIWORD(lp) - 2 * m, SWP_NOZORDER);
        }
        return 0;
    case WM_CLOSE:  // ×: as Cancel
        close();
        return 0;
    }
    return DefWindowProcW(wnd_, msg, wp, lp);
}

}  // namespace rty::app
