#include "rty/app/about_page.h"
#include <shellapi.h>
#include "rty/app/app_icon.h"

namespace rty::app {

/// The Copy details row's description before a copy.
static const wchar_t* const DETAILS_NOTE =
    L"Copies what we need to know (version, PC, plugins, settings) to paste "
    L"into a bug report. Nothing that was said is in it";
/// It after a copy: the details go into a public issue, so the user reads them first.
static const wchar_t* const COPIED_NOTE = L"Copied. Check it before you post it: issues on GitHub are public";

AboutPage::AboutPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, Setup setup)
    : setup_(std::move(setup)), view_(inst, parent, fonts, palette), details_note_(DETAILS_NOTE) {
    Page& p = view_;
    p.group(L"");
    Page::RowId top =
        p.row(L"R-TP0 " + setup_.version, L"Live subtitles for what you hear. Free and open source (MIT)", -1, 0xE946);
    const int size = MulDiv(20, GetDpiForWindow(parent), 96);
    if (SUCCEEDED(LoadIconWithScaleDown(inst, MAKEINTRESOURCEW(RTY_IDI_APP), size, size, &logo_)))
        p.set_row_image(top, logo_);
    p.add_button(top, L"What's new", [this] { open("whats-new"); }, false, true);

    p.group(L"Help");
    Page::RowId again =
        p.row(L"Set up again", L"Go through the first start's steps again: the sound, languages and speech model");
    p.add_button(again, L"Set up", [this] { run_setup(); });  // not "Start": Home's Start turns listening on
    details_row_ = p.row(L"Something doesn't work", details_note_);
    p.add_button(details_row_, L"Copy details", [this] { copy_details(); });
    p.add_button(details_row_, L"Report a problem", [this] {  // a window: no outward glyph
        if (setup_.report) setup_.report();
    });
    Page::RowId log =
        p.row(L"Open log folder",
              L"For the full log. Check it before you share it: it can contain device names and folder paths");
    p.add_link(log, [this] { open("log-folder"); }, true);
    Page::RowId guide = p.row(L"Guide", L"How to use R-TP0, step by step");
    p.add_link(guide, [this] { open("guide"); }, true);

    p.group(L"Privacy");
    p.row(L"Everything runs on this PC", L"R-TP0 goes online only to download a speech model you pick");

    p.group(L"Starting");
    start_row_ = p.row(L"Start with Windows", start_text());
    p.set_id(start_row_, "autostart");
    autostart_ = p.add_toggle(start_row_, autostart(), [this](bool on) { set_autostart(on); });

    p.group(L"Licenses");
    Page::RowId notices = p.row(L"Third-party software", L"whisper.cpp, Whisper models and more, all free licenses");
    p.add_link(notices, [this] { open("notices"); }, true);
    p.arrange();
}

AboutPage::~AboutPage() {
    if (logo_) DestroyIcon(logo_);
}

std::wstring AboutPage::target(const std::string& name) const {
    if (name == "whats-new") return L"https://github.com/cag0x/R-TP0/releases";
    if (name == "guide") return L"https://github.com/cag0x/R-TP0#first-start";
    if (name == "notices") return setup_.notices;
    if (name == "log-folder") return setup_.log_dir;
    return L"";
}

void AboutPage::open(const std::string& name) const {
    std::wstring t = target(name);
    if (!t.empty()) ShellExecuteW(nullptr, L"open", t.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

std::wstring AboutPage::start_text() const {
    std::wstring keys = setup_.listen_keys ? setup_.listen_keys() : L"";
    return L"R-TP0 waits in the corner of the taskbar" + (keys.empty() ? L"" : L", ready for " + keys) +
           L". Double-click its icon to open this window";
}

void AboutPage::refresh() {
    view_.set_description(start_row_, start_text());
    view_.set_on(autostart_, autostart());
}

bool AboutPage::autostart() const {
    if (RegGetValueW(HKEY_CURRENT_USER, setup_.run_key.c_str(), setup_.run_value.c_str(), RRF_RT_REG_SZ, nullptr,
                     nullptr, nullptr) != ERROR_SUCCESS)
        return false;
    // Task Manager and Windows Settings turn a start off without touching Run (issue #223): 02 or 06 on, 03 or 07 off
    BYTE state[12] = {};
    DWORD size = sizeof state;
    LSTATUS s = RegGetValueW(HKEY_CURRENT_USER, setup_.approved_key.c_str(), setup_.run_value.c_str(),
                             RRF_RT_REG_BINARY, nullptr, state, &size);
    return s != ERROR_SUCCESS || size == 0 || (state[0] & 1) == 0;
}

bool AboutPage::set_autostart(bool on) {
    bool ok;
    if (on) {
        wchar_t exe[MAX_PATH];
        GetModuleFileNameW(nullptr, exe, MAX_PATH);
        std::wstring quoted = L"\"" + std::wstring(exe) + L"\"";  // as the installer writes it
        ok = RegSetKeyValueW(HKEY_CURRENT_USER, setup_.run_key.c_str(), setup_.run_value.c_str(), REG_SZ,
                             quoted.c_str(), DWORD((quoted.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS;
    } else {
        LSTATUS s = RegDeleteKeyValueW(HKEY_CURRENT_USER, setup_.run_key.c_str(), setup_.run_value.c_str());
        ok = s == ERROR_SUCCESS || s == ERROR_FILE_NOT_FOUND;
    }
    // Windows' "off" from Task Manager would outlast both; without it Windows takes the start as on
    LSTATUS s = RegDeleteKeyValueW(HKEY_CURRENT_USER, setup_.approved_key.c_str(), setup_.run_value.c_str());
    ok = ok && (s == ERROR_SUCCESS || s == ERROR_FILE_NOT_FOUND);
    // The toggle shows what the registry says, also when it refused.
    view_.set_on(autostart_, autostart());
    return ok;
}

bool AboutPage::run_setup() const {
    if (!setup_.run_setup) return false;
    setup_.run_setup();
    return true;
}

bool AboutPage::copy_details() {
    bool ok = copy_to_clipboard(view_.hwnd(), setup_.details());
    if (ok) {
        details_note_ = COPIED_NOTE;
        view_.set_description(details_row_, details_note_);
    }
    return ok;
}

}  // namespace rty::app
