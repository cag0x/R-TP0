/// @file
/// Implementation of rty/app/first_run.h.
/// @ingroup app
#include "rty/app/first_run.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "rty/app/app_icon.h"
#include "rty/app/model_page.h"
#include "rty/app/setups.h"
#include "rty/core/download.h"
#include "rty/core/utf8.h"

namespace rty::app {

namespace {

const int CLIENT_W = 720;        ///< the window's client width at 100 % (the design's dialog)
const int CLIENT_H = 640;        ///< its client height
const int MARGIN = 40;           ///< left and right of the content
const int FOOTER = 64;           ///< the footer's height
const int BODY_TOP = 150;        ///< where a step's controls start
const UINT_PTR METER_TIMER = 1;  ///< redraws the Sound step's levels, every 50 ms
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
    steps_ = {WELCOME, SOUND, LANGUAGES, TRY};
    set_palette(palette);
}

FirstRun::~FirstRun() {
    page_.reset();
    DestroyWindow(wnd_);
}

void FirstRun::show() {
    // An engine without language settings has no Languages step; one without a catalog no Model step.
    steps_ = {WELCOME, SETUP, SOUND};
    if (hooks_.languages && !hooks_.languages().empty()) steps_.push_back(LANGUAGES);
    if (hooks_.models && !hooks_.models().empty()) steps_.push_back(MODEL);
    steps_.push_back(TRY);
    model_pick_.clear();
    setup_pick_.clear();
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
    const bool list_open = SendMessageW(msg.hwnd, CB_GETDROPPEDSTATE, 0, 0) != 0;  // Esc closes that first
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE && !list_open) {      // as ×: skip
        close(true);
        return true;
    }
    // Held down, Enter goes one step on, not through all of them (nothing here takes repeated ones).
    if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN && (msg.lParam & (1 << 30))) return true;
    if (msg.message == WM_KEYDOWN && !keyboard_) {  // the focus ring from now on, as in Windows' own dialogs
        keyboard_ = true;
        for (HWND b : {skip_, back_, next_}) InvalidateRect(b, nullptr, FALSE);
    }
    return enter_presses(msg) || IsDialogMessageW(wnd_, &msg);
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
    const bool keyboard_here = IsChild(wnd_, GetFocus()) != FALSE;
    KillTimer(wnd_, METER_TIMER);
    meters_.clear();  // their captures stop
    cards_.clear();
    dropdowns_.clear();
    download_row_ = -1;
    download_bar_ = nullptr;
    picked_ = -1;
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
    case SOUND:
        title_ = L"Where do the voices come from?";
        text_ = L"Play something with speech now. The bar moves for the right one.";
        build_sound();
        break;
    case SETUP:
        title_ = L"What do you want to do?";
        text_ = L"We set up the rest to match. You can change it any time.";
        build_setup();
        break;
    case LANGUAGES:
        title_ = L"Which languages?";
        text_ = L"You can change these any time on the Home page.";
        build_languages();
        break;
    case MODEL:
        title_ = L"Pick the speech model";  // not "Download": the picked one may be there already, and its row says so
        text_ = L"The model is what understands speech. It's downloaded once and stays on your PC.";
        build_model();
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
    name_next();
    ShowWindow(back_, step == WELCOME ? SW_HIDE : SW_SHOW);
    ShowWindow(skip_, last ? SW_HIDE : SW_SHOW);
    // It was on the old step's page, or on a button this step doesn't have.
    if (keyboard_here && !IsChild(wnd_, GetFocus())) SetFocus(next_);
    layout();
    InvalidateRect(wnd_, nullptr, TRUE);
}

void FirstRun::build_try() {
    page_ = std::make_unique<Page>(inst_, wnd_, fonts_, palette_);
    page_->group(L"");
    Page::RowId ready = page_->row(L"Ready", hooks_.summary ? hooks_.summary() : L"");
    ready_row_ = ready;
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
    SetTimer(wnd_, METER_TIMER, 50, nullptr);  // follows a download still running
}

HWND FirstRun::add_level(Page::RowId row, const float* level) {
    // The track, and the level in the "fine" color.
    return page_->add_drawn(row, 120, L"Level", [level](HDC dc, const RECT& r, const Palette& p) {
        RECT track{r.left, (r.top + r.bottom) / 2 - px(3), r.right, (r.top + r.bottom) / 2 + px(3)};
        HBRUSH t = CreateSolidBrush(p.border), f = CreateSolidBrush(p.ok);
        FillRect(dc, &track, t);
        RECT fill = track;
        fill.right = track.left + (int)((track.right - track.left) * std::clamp(*level, 0.0f, 1.0f));
        FillRect(dc, &fill, f);
        DeleteObject(t);
        DeleteObject(f);
    });
}

void FirstRun::add_card(Page::RowId row, bool selected, std::function<void()> chosen) {
    size_t i = cards_.size();
    HWND radio = page_->add_radio(row, selected, [this, i] {
        picked_ = (int)i;
        cards_[i].chosen();
    });
    cards_.push_back({radio, std::move(chosen)});
    if (selected) picked_ = (int)i;
}

std::wstring FirstRun::about(const Meter& m) const {
    if (!m.source.device) {
        std::wstring now = hooks_.default_output ? hooks_.default_output() : L"";
        return L"Everything you hear: games, videos, calls" + (now.empty() ? L"" : L". Now: " + now);
    }
    if (!m.source.microphone) return L"Only what plays on this device";
    return m.capture && !m.failed ? L"Listening… say something"
                                  : L"Your own voice, or people in the room. Pick it to test it";
}

void FirstRun::meter(size_t i) {
    Meter& m = *meters_[i];
    if (m.capture) return;
    m.capture =
        std::make_unique<audio::CaptureWorker>();  // opens on its own thread: a device that can't shows no level
    Meter* mp = &m;
    auto sink = [mp](const float* s, size_t n) {
        float peak = 0;
        for (size_t k = 0; k < n; ++k) peak = std::max(peak, std::fabs(s[k]));
        float old = mp->peak.load();
        while (peak > old && !mp->peak.compare_exchange_weak(old, peak)) {}
    };
    m.capture->want(m.source.device ? &*m.source.device : nullptr, sink);
    if (m.source.microphone && m.row >= 0) page_->set_description(m.row, about(m));
}

namespace {

/// A download's progress as the Model step shows it: "42% of 181 MB, about 2 minutes left"; the time once the rate is
/// measured.
/// @param d The download.
/// @return The text; "" if it isn't running.
std::wstring progress_text(const Download& d) {
    if (!d.running()) return L"";
    if (!d.got && !d.total) return L"starting";
    if (!d.total) return widen(download::describe(d.got, 0, d.bytes_per_second));
    std::string left = download::time_left(d.got, d.total, d.bytes_per_second);
    return std::to_wstring(d.got * 100 / d.total) + L"% of " + size_text(d.total) +
           (left.empty() ? L"" : L", " + widen(left));
}

/// How much of a download is in, for its bar.
/// @param d The download.
/// @return 0..1; 0 if its size isn't known.
float fraction(const Download& d) { return d.total ? std::min(1.0f, float(d.got) / float(d.total)) : 0; }

/// Whether a model fits a graphics card: what it needs, and 1 GB left for the rest (a game).
/// @param m The model.
/// @param gpu The card.
/// @return True if it does.
bool fits(const FirstRunModel& m, const Gpu& gpu) { return m.vram_bytes + (1ull << 30) <= gpu.total_bytes; }

}  // namespace

size_t FirstRun::advise(const std::vector<FirstRunModel>& models, std::wstring& advice, size_t& recommended) const {
    auto at = [&](const std::string& id) -> size_t {
        for (size_t i = 0; i < models.size(); ++i)
            if (models[i].id == id) return i;
        return models.size();
    };
    // The catalog's recommended model (Balanced), a smaller one if it doesn't fit; without a graphics card, the first.
    size_t pick = 0;
    for (size_t i = 0; i < models.size(); ++i)
        if (models[i].recommended) pick = i;
    std::optional<Gpu> gpu = hooks_.gpu ? hooks_.gpu() : std::nullopt;
    if (!gpu) {
        pick = 0;
        advice =
            L"No graphics card found: models run on the processor, slowly. We picked " + models[0].card + L" for you.";
    } else {
        while (pick > 0 && !fits(models[pick], *gpu)) --pick;
        std::wstring name = widen(gpu->name);
        bool all = std::all_of(models.begin(), models.end(), [&](auto& m) { return fits(m, *gpu); });
        advice = all ? L"Your graphics card (" + name + L") runs every model."
                     : L"Your graphics card (" + name + L") has " + size_text(gpu->total_bytes) + L": " +
                           models.back().card + L" may be slow, or leave little for games.";
        advice += L" We picked " + models[pick].card + L" for you.";
    }
    recommended = pick;
    std::string now = hooks_.model ? hooks_.model() : "";
    if (!model_pick_.empty() && at(model_pick_) < models.size()) return at(model_pick_);  // the user's pick
    if (at(now) < models.size() && models[at(now)].on_disk) return at(now);  // the model in use, downloaded
    for (size_t i = models.size(); i-- > 0;)
        if (models[i].on_disk) return i;  // a downloaded one, not to download another
    return pick;
}

void FirstRun::build_model() {
    page_ = std::make_unique<Page>(inst_, wnd_, fonts_, palette_);
    models_ = hooks_.models ? hooks_.models() : std::vector<FirstRunModel>{};
    std::wstring advice;
    size_t advised = 0, pick = advise(models_, advice, advised);
    page_->info(Page::Info::Message, advice);
    page_->group(L"");
    for (size_t i = 0; i < models_.size(); ++i) {
        const FirstRunModel& m = models_[i];
        Page::RowId row = page_->row(m.card, m.description);
        std::string id = m.id;
        add_card(row, i == pick, [this, id] {
            model_pick_ = id;
            name_next();
        });
        if (i == advised) page_->add_pill(row, L"Recommended", true);
        page_->add_pill(row, m.on_disk ? L"\u2713 Downloaded" : size_text(m.download_bytes));
    }
    if (pick < models_.size()) model_pick_ = models_[pick].id;
    // While a download runs: what it is, its bar and Cancel.
    download_seen_ = hooks_.download_state ? hooks_.download_state() : Download{};
    if (download_seen_.running()) {
        page_->group(L"");
        std::wstring card = widen(download_seen_.model);
        for (auto& m : models_)
            if (m.id == download_seen_.model) card = m.card;
        download_row_ = page_->row(L"Downloading " + card, progress_text(download_seen_));
        download_done_ = fraction(download_seen_);
        download_bar_ =
            page_->add_drawn(download_row_, 160, L"Progress", [this](HDC dc, const RECT& r, const Palette& p) {
                RECT track{r.left, (r.top + r.bottom) / 2 - px(2), r.right, (r.top + r.bottom) / 2 + px(2)};
                HBRUSH t = CreateSolidBrush(p.border), f = CreateSolidBrush(p.accent);
                FillRect(dc, &track, t);
                RECT fill = track;
                fill.right = track.left + (int)((track.right - track.left) * download_done_);
                FillRect(dc, &fill, f);
                DeleteObject(t);
                DeleteObject(f);
            });
        page_->add_button(download_row_, L"Cancel", [this] {
            if (hooks_.cancel_download) hooks_.cancel_download();
        });
    }
    page_->arrange();
    ShowWindow(page_->hwnd(), SW_SHOW);
    SetTimer(wnd_, METER_TIMER, 50, nullptr);  // follows the download
}

void FirstRun::name_next() {
    if (step_ != MODEL) return;
    bool download = download_row_ < 0;  // while one runs, Next goes on
    for (auto& m : models_)
        if (m.id == model_pick_ && m.on_disk) download = false;
    SetWindowTextW(next_, download ? L"Download" : L"Next");
    InvalidateRect(next_, nullptr, TRUE);
}

bool FirstRun::next_from_model() {
    if (hooks_.download_state && hooks_.download_state().running())
        return true;  // it goes on while we go on; Try it waits for it
    for (auto& m : models_) {
        if (m.id != model_pick_) continue;
        if (m.on_disk) {
            if (hooks_.set_model) hooks_.set_model(m.id);
            return true;
        }
        if (!hooks_.download || !hooks_.download(m.id)) return true;  // another download runs: Try it waits for it
        go(MODEL);                                                    // the same step, now with the download's row
        return false;
    }
    return true;
}

void FirstRun::follow_download() {
    Download now = hooks_.download_state ? hooks_.download_state() : Download{};
    bool running = now.running();
    std::wstring detail = progress_text(now);
    if (step_ == TRY && start_) {  // Start waits for the model
        EnableWindow(start_, !running);
        std::wstring summary = hooks_.summary ? hooks_.summary() : L"";
        page_->set_description(ready_row_, running ? L"Waiting for the model: " + detail : summary);
    }
    if (step_ != MODEL) return;
    bool was = download_seen_.running(), other = running && now.model != download_seen_.model;
    download_seen_ = now;
    // Started or ended, or another one started between two looks (#241): the cards (✓ Downloaded) and the row change.
    if (running != was || other) {
        go(MODEL);
        if (now.phase == Download::Phase::Failed) page_->info(Page::Info::Error, widen(now.error));
        return;
    }
    if (running && download_row_ >= 0) {
        page_->set_description(download_row_, detail);
        download_done_ = fraction(now);
        InvalidateRect(download_bar_, nullptr, FALSE);
    }
}

void FirstRun::build_setup() {
    page_ = std::make_unique<Page>(inst_, wnd_, fonts_, palette_);
    // The ready-made setups, then Something else: the settings stay as they are (a fresh install's are the defaults).
    std::vector<Setup> cards;
    for (auto& s : setups())
        if (s.id != CUSTOM_SETUP) cards.push_back(s);
    cards.push_back({"other", "Something else", "Leave everything as it is and set it up yourself"});
    if (setup_pick_.empty()) {  // the setup in use; one set up by hand is Something else
        std::string now = current_setup();
        setup_pick_ = now == CUSTOM_SETUP ? "other" : now;
    }
    page_->group(L"");
    for (auto& s : cards) {
        Page::RowId row = page_->row(widen(s.name), widen(s.description));
        std::string id = s.id, applies = s.id == "other" ? "" : s.id;
        add_card(row, id == setup_pick_, [this, id, applies] {
            setup_pick_ = id;
            std::string why;
            bool ok = applies.empty() || apply_setup(applies, why);
            page_->info(ok ? Page::Info::None : Page::Info::Warning,
                        ok ? L"" : L"Part of this setup couldn't be set: " + widen(why));
        });
    }
    page_->arrange();
    ShowWindow(page_->hwnd(), SW_SHOW);
}

void FirstRun::build_languages() {
    page_ = std::make_unique<Page>(inst_, wnd_, fonts_, palette_);
    page_->group(L"");
    for (auto& c : hooks_.languages ? hooks_.languages() : std::vector<FirstRunChoice>{}) {
        Page::RowId row = page_->row(c.label, c.description);
        int selected = -1;
        for (size_t i = 0; i < c.values.size(); ++i)
            if (c.values[i] == c.value) selected = (int)i;
        std::string key = c.key;
        std::vector<std::string> values = c.values;
        HWND d = page_->add_dropdown(row, c.labels, selected, [this, key, values](int i) {
            if (hooks_.set_language && i >= 0 && i < (int)values.size()) hooks_.set_language(key, values[i]);
        });
        dropdowns_.push_back({c, d});
    }
    page_->arrange();
    ShowWindow(page_->hwnd(), SW_SHOW);
}

void FirstRun::build_sound() {
    page_ = std::make_unique<Page>(inst_, wnd_, fonts_, palette_);
    page_->group(L"");
    std::string now = hooks_.source ? hooks_.source() : "";
    for (auto& src : hooks_.sources ? hooks_.sources() : std::vector<FirstRunSource>{}) {
        auto m = std::make_unique<Meter>();
        m->source = src;
        // Speaker and microphone glyphs, in both Segoe Fluent Icons and Segoe MDL2 Assets.
        Page::RowId row = page_->row(src.label, about(*m), -1, src.microphone ? 0xE720 : 0xE767);
        m->row = row;
        size_t i = meters_.size();
        add_card(row, src.id == now, [this, i] {
            if (hooks_.set_source) hooks_.set_source(meters_[i]->source.id);
            for (size_t k = 0; k < meters_.size(); ++k)  // only the picked microphone is open
                if (meters_[k]->source.microphone && k != i && meters_[k]->capture) {
                    meters_[k]->capture.reset();
                    page_->set_description(meters_[k]->row, about(*meters_[k]));
                }
            meter(i);
        });
        if (src.recommended) page_->add_pill(row, L"Recommended", true);
        m->bar = add_level(row, &m->shown);
        meters_.push_back(std::move(m));
    }
    for (size_t i = 0; i < meters_.size(); ++i)
        if (!meters_[i]->source.microphone || (int)i == picked_) meter(i);
    page_->arrange();
    ShowWindow(page_->hwnd(), SW_SHOW);
    SetTimer(wnd_, METER_TIMER, 50, nullptr);
}

void FirstRun::stop_meters() {
    for (auto& m : meters_) m->capture.reset();
}

void FirstRun::close(bool skipped) {
    ShowWindow(wnd_, SW_HIDE);
    KillTimer(wnd_, METER_TIMER);
    meters_.clear();  // the captures stop
    cards_.clear();
    page_.reset();  // a step's meters and captures stop with its page
    start_ = nullptr;
    download_row_ = -1;  // the download goes on: only Cancel stops it
    download_bar_ = nullptr;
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
        RECT b = body();  // the cards span the strip; the page keeps room for a scroll bar only when it scrolls
        MoveWindow(page_->hwnd(), b.left, b.top, b.right - b.left, b.bottom - b.top, TRUE);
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
            else if (step_ != MODEL || next_from_model())
                go(neighbour(true));
        }
    } else if (arg.rfind("pick ", 0) == 0) {
        int n = atoi(arg.c_str() + 5);
        if (!visible() || n < 1 || n > (int)cards_.size()) return "err no card " + arg.substr(5) + " on this step";
        page_->set_radio(cards_[n - 1].radio);
        picked_ = n - 1;
        cards_[n - 1].chosen();
    } else if (arg == "cancel") {
        if (step_ != MODEL || download_row_ < 0) return "err no download on this step";
        if (hooks_.cancel_download) hooks_.cancel_download();
        follow_download();
    } else if (arg.rfind("choose ", 0) == 0) {
        size_t sp = arg.find(' ', 7);
        std::string key = arg.substr(7, sp == std::string::npos ? sp : sp - 7);
        std::string value = sp == std::string::npos ? "" : arg.substr(sp + 1);
        for (auto& [c, d] : dropdowns_) {
            if (c.key != key) continue;
            for (size_t i = 0; i < c.values.size(); ++i)
                if (c.values[i] == value) {
                    SendMessageW(d, CB_SETCURSEL, i, 0);
                    if (hooks_.set_language) hooks_.set_language(key, value);
                    return command("state");
                }
            return "err no " + value + " for " + key;
        }
        return "err no drop-down " + key + " on this step";
    } else if (!arg.empty() && arg != "state")
        return "err usage: firstrun [state | show | next | back | skip | pick <n> | choose <key> <value> | cancel]";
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
    if (step_ == TRY && start_) out += std::string(" | start=") + (IsWindowEnabled(start_) ? "on" : "waiting");
    if (step_ == MODEL && page_) {
        out += " | model=" + model_pick_;
        if (download_row_ >= 0) out += " | downloading";
    }
    if (page_ && !page_->info_text().empty()) out += " | info=" + narrow(page_->info_text());
    if (!cards_.empty()) out += " | picked=" + std::to_string(picked_ + 1);
    if (step_ == SOUND) {
        int running = 0;
        for (auto& m : meters_) running += m->capture && m->capture->state().recording;
        out += " | meters=" + std::to_string(running);
    }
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
        draw_and_commit(dc, ps.rcPaint, [this](HDC mem) { paint(mem); });
        EndPaint(wnd_, &ps);
        return 0;
    }
    case WM_CTLCOLORBTN: {  // the owner-drawn buttons' corners
        static HBRUSH brush = nullptr;
        if (brush) DeleteObject(brush);
        brush = CreateSolidBrush(palette_.surface);
        return (LRESULT)brush;
    }
    case WM_TIMER:  // the levels: the loudest since the last draw, falling slowly
        if (wp == METER_TIMER && ticks_ % 10 == 9) follow_download();
        if (wp == METER_TIMER && ++ticks_ % 20 == 0)  // once a second: Windows' default output may have changed
            for (auto& m : meters_)
                if (!m->source.device) page_->set_description(m->row, about(*m));
        if (wp == METER_TIMER)
            for (auto& m : meters_) {  // a microphone that can't be opened doesn't ask to be talked into
                bool failed = m->source.microphone && m->capture && !m->capture->state().why.empty();
                if (failed == m->failed || m->row < 0) continue;
                m->failed = failed;
                page_->set_description(m->row, about(*m));
            }
        if (wp == METER_TIMER)
            for (auto& m : meters_) {
                float peak = m->peak.exchange(0), db = peak > 0 ? 20 * std::log10(peak) : -100;
                m->shown = std::max(std::clamp((db + 60) / 60, 0.0f, 1.0f), m->shown * 0.85f);
                InvalidateRect(m->bar, nullptr, FALSE);
            }
        return 0;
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
    case DM_GETDEFID:  // Enter elsewhere, such as on a card: without this it's IDOK, which is ID_SKIP
        return MAKELRESULT(ID_NEXT, DC_HASDEFID);
    case WM_CLOSE:  // ×: skip
        close(true);
        return 0;
    }
    return DefWindowProcW(wnd_, msg, wp, lp);
}

}  // namespace rty::app
