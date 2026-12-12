/// @file
/// Implementation of rty/app/home_page.h.
/// @ingroup app
#include "rty/app/home_page.h"
#include <algorithm>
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
                   FindPage find, std::function<void(const std::string&)> go)
    : view_(inst, parent, fonts, palette), input_(input), go_(std::move(go)) {
    std::string engine;
    input_.get("engine", engine);
    engine_ = find(engine);
    std::string keys;  // the shortcut, to name it on the Start card
    if (PluginPage* shortcuts = find("shortcuts")) shortcuts->get("listen", keys);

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
    shortcut_ = widen(keys);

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
        const char* page;
    };
    for (const Link& l :
         {Link{L"Speech detection", L"When R-TP0 hears speech, and how it cuts it into clips", "speech detection"},
          Link{L"Speech model", L"The model that turns speech into text, and the graphics card it uses",
               "speech model"},
          Link{L"Shortcuts", L"Keys that work everywhere, also inside games", "shortcuts"}}) {
        Page::RowId r = view_.row(l.label, l.description);
        std::string page = l.page;
        view_.add_link(r, [this, page] { go_(page); });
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

void HomePage::refresh() {
    std::string on;
    input_.get("listen", on);
    bool listening = on == "true";
    view_.set_label(start_, listening ? L"Listening" : L"R-TP0 is off");
    std::wstring keys = shortcut_.empty() ? L"" : L" or " + shortcut_;
    view_.set_description(start_, listening ? L"Subtitles show what's said. Stop" + keys + L" ends it."
                                            : L"Start" + keys + L" shows subtitles of what's said.");
    SetWindowTextW(start_button_, listening ? L"Stop" : L"Start");
    InvalidateRect(start_button_, nullptr, TRUE);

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
