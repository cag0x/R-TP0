/// @file
/// Implementation of rty/app/outputs_page.h.
/// @ingroup app
#include "rty/app/outputs_page.h"
#include "rty/core/utf8.h"

namespace rty::app {

OutputsPage::OutputsPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette,
                         outputs::Router& router, std::map<std::string, OutputLabel> labels,
                         std::function<void(const std::string&)> open, const logging::Logger& parent_log)
    : router_(router), log_("outputs-page", parent_log), view_(inst, parent, fonts, palette) {
    labels["on-screen"] = {L"Subtitles on screen", L"Over your game or video", true};
    view_.group(L"");
    rows_.reserve(router_.rows().size());  // the callbacks keep pointers to rows
    for (auto& out : router_.rows()) {
        const OutputLabel& label = labels[out.name];
        rows_.push_back({out.name, label.name.empty() ? widen(out.name) : label.name, nullptr});
        Row* r = &rows_.back();
        std::wstring about = label.description;  // SPEC section 3: no final period (a plugin's text may have one)
        if (!about.empty() && about.back() == L'.') about.pop_back();
        auto id = view_.row(r->shown, about);
        view_.set_id(id, out.name);
        r->toggle = view_.add_toggle(id, out.running, [this, r](bool on) {
            if (syncing_) return;
            if (!router_.set_enabled(r->name, on)) LOG_WARN(log_, "%s couldn't start", r->name.c_str());
            if (on_switched) on_switched();  // the window refreshes every page, this one too
        });
        if (label.page && open) view_.add_link(id, [open, name = out.name] { open(name); });
    }
    view_.footnote(L"Plugins that send subtitles somewhere else appear here");  // #54 W2
    refresh();
}

void OutputsPage::refresh() {
    syncing_ = true;
    std::wstring problems;
    for (auto& r : rows_) {
        const outputs::Router::Row* out = router_.find(r.name);
        if (!out) continue;
        SendMessageW(r.toggle, BM_SETCHECK, out->running ? BST_CHECKED : BST_UNCHECKED, 0);
        InvalidateRect(r.toggle, nullptr, TRUE);
        if (!out->running && out->status != "off")  // it couldn't start: where to see why, in plain words
            problems += (problems.empty() ? L"" : L"\n") + r.shown +
                        L" couldn't start. To see why, open the log folder in About and help.";
    }
    syncing_ = false;
    view_.info(problems.empty() ? Page::Info::None : Page::Info::Error, problems);
    view_.arrange();
}

bool OutputsPage::set(const std::string& name, bool on) {
    for (auto& r : rows_) {
        if (r.name != name) continue;
        SendMessageW(r.toggle, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(view_.hwnd(), WM_COMMAND, MAKEWPARAM(0, BN_CLICKED), (LPARAM)r.toggle);  // as a click
        return true;
    }
    return false;
}

}  // namespace rty::app
