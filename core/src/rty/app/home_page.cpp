/// @file
/// Implementation of rty/app/home_page.h.
/// @ingroup app
#include "rty/app/home_page.h"
#include <algorithm>
#include "rty/app/page_ids.h"
#include "rty/app/setups.h"
#include "rty/app/warnings.h"
#include "rty/core/utf8.h"

namespace rty::app {

using plugins::Field;

/// What a drop-down shows for a choice.
/// @param f The field.
/// @param i The choice's place.
/// @return Its label, or the value itself.
static std::wstring choice_label(const Field& f, size_t i) {
    return widen(i < f.choice_labels.size() ? f.choice_labels[i] : f.choices[i]);
}

HomePage::HomePage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, PluginPage& input,
                   FindPage find, std::function<void(const std::string&)> go,
                   std::function<void(const std::string&)> use_setup)
    : view_(inst, parent, fonts, palette), input_(input), go_(std::move(go)), use_setup_(std::move(use_setup)) {
    std::string engine;
    input_.get("engine", engine);
    engine_ = find(engine);

    view_.group(L"");
    start_ = view_.row(L"", L"");
    start_button_ = view_.add_button(
        start_, L"Start",
        [this] {
            std::string on, why;
            input_.get("listen", on);
            input_.set("listen", on == "true" ? "false" : "true", why);
        },
        true);

    // The setups (#80) are read when they're there: they're loaded after the pages (refresh() fills the list).
    view_.group(L"What it's for");
    setup_ = view_.row(L"Use R-TP0 for", L"");
    setup_list_ = view_.add_dropdown(setup_, {}, -1, [this](int i) {
        if (i < 0 || i >= (int)setup_ids_.size() || setup_ids_[(size_t)i] == CUSTOM_SETUP) return;
        if (use_setup_) use_setup_(setup_ids_[(size_t)i]);
        refresh();
    });

    view_.group(L"What to listen to");
    if (const Field* source = input_.field("source")) add_choice(input_, *source);

    // shortcut: built for the engine chosen when the page is made; another engine's languages show once the settings
    // window rebuilds Home (a plugin page added). Rebuild on an engine change when there are two engines to pick.
    if (engine_ && !engine_->primary_fields().empty()) {
        view_.group(L"Languages");
        for (const Field* f : engine_->primary_fields())
            if (f->type == Field::Type::Choice) add_choice(*engine_, *f);
    }

    view_.group(L"More");
    struct Link {
        const wchar_t* label;
        const wchar_t* description;
        std::string page;
    };
    for (const Link& l :
         {Link{L"Listening", L"When R-TP0 hears speech, and when a new line starts", page_id::LISTENING},
          Link{L"Speech model", L"The model that turns speech into text, and the graphics card it uses",
               page_id::SPEECH_MODEL},
          Link{L"Shortcuts", L"Keys that work everywhere, also inside games", page_id::SHORTCUTS}}) {
        Page::RowId r = view_.row(l.label, l.description);
        view_.add_link(r, [this, page = l.page] { go_(page); });
    }

    input_.on_update = [this](const std::string&) { refresh(); };
    if (engine_) engine_->on_update = [this](const std::string&) { refresh(); };
    refresh();
}

HomePage::~HomePage() {
    input_.on_update = nullptr;
    if (engine_) engine_->on_update = nullptr;
}

void HomePage::add_choice(PluginPage& page, const Field& f) {
    Page::RowId r = view_.row(widen(f.label), widen(f.description));
    view_.set_id(r, page.plugin() + "." + f.key);
    std::vector<std::wstring> items;
    for (size_t i = 0; i < f.choices.size(); ++i) items.push_back(choice_label(f, i));
    PluginPage* p = &page;
    std::string key = f.key;
    HWND control = view_.add_dropdown(r, items, -1, [p, key](int i) {
        const Field* field = p->field(key);
        std::string why;
        if (field && i >= 0 && i < (int)field->choices.size()) p->set(key, field->choices[i], why);
    });
    choices_.push_back({p, key, control});
}

std::wstring HomePage::setup_shown() const {
    wchar_t text[256] = L"";
    GetWindowTextW(setup_list_, text, 256);
    return text;
}

void HomePage::refresh() {
    // The current warning as the bar at the top (greta): the problem, what to do, the fix, a ✕ to close it.
    if (const Warning* w = current_warning()) {
        std::string id = w->id;
        std::function<void()> act = w->act;
        view_.info(
            is_error(id) ? Page::Info::Error : Page::Info::Warning, w->text, w->title, w->action,
            [this, id, act] {
                std::string why;
                if (act)
                    act();
                else if (id.rfind("shortcut:", 0) == 0)
                    go_(page_id::SHORTCUTS);
                else  // listen, download: listening again loads, downloads or opens the device again
                    input_.set("listen", "true", why);
            },
            [id] { dismiss_warning(id); }, w->details);
    } else {
        view_.info(Page::Info::None, L"");
    }
    std::string on;
    input_.get("listen", on);
    bool listening = on == "true";
    view_.set_label(start_, listening ? L"Listening" : L"R-TP0 is off");
    view_.set_description(start_, listening ? L"Subtitles appear at the bottom of your screen as people speak"
                                            : L"Press Start, then play something with speech. Subtitles appear at "
                                              L"the bottom of your screen");
    SetWindowTextW(start_button_, listening ? L"Stop" : L"Start");
    InvalidateRect(start_button_, nullptr, TRUE);

    std::vector<Setup> all = setups();
    std::string current = current_setup();
    std::vector<std::string> ids;
    for (auto& s : all)
        if (s.id != CUSTOM_SETUP || current == CUSTOM_SETUP)
            ids.push_back(s.id);  // "My own settings" only when it's so
    if (ids != setup_ids_) {
        setup_ids_ = ids;
        SendMessageW(setup_list_, CB_RESETCONTENT, 0, 0);
        for (auto& id : ids)
            for (auto& s : all)
                if (s.id == id) SendMessageW(setup_list_, CB_ADDSTRING, 0, (LPARAM)widen(s.name).c_str());
        view_.fit_dropdown(setup_list_);
        view_.arrange();
    }
    for (size_t i = 0; i < ids.size(); ++i)
        if (ids[i] == current) {
            SendMessageW(setup_list_, CB_SETCURSEL, i, 0);
            for (auto& s : all)
                if (s.id == current)  // greta: "My own settings" warns what picking another one changes
                    view_.set_description(setup_, current == CUSTOM_SETUP
                                                      ? L"Your own settings. Picking a setup changes the sound, "
                                                        L"outputs and speech detection"
                                                      : widen(s.description));
        }

    for (auto& c : choices_) {  // a Choice's list changes as devices come and go
        const Field* f = c.page->field(c.key);
        if (!f) continue;
        if ((size_t)SendMessageW(c.control, CB_GETCOUNT, 0, 0) != f->choices.size()) {
            SendMessageW(c.control, CB_RESETCONTENT, 0, 0);
            for (size_t i = 0; i < f->choices.size(); ++i)
                SendMessageW(c.control, CB_ADDSTRING, 0, (LPARAM)choice_label(*f, i).c_str());
            view_.fit_dropdown(c.control);
            view_.arrange();
        }
        std::string value;
        c.page->get(c.key, value);
        auto at = std::find(f->choices.begin(), f->choices.end(), value);
        SendMessageW(c.control, CB_SETCURSEL, at == f->choices.end() ? (WPARAM)-1 : (WPARAM)(at - f->choices.begin()),
                     0);
    }
}

std::vector<std::string> HomePage::describe() const { return view_.describe(); }

}  // namespace rty::app
