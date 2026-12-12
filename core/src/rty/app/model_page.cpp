/// @file
/// Implementation of rty/app/model_page.h.
/// @ingroup app
#include "rty/app/model_page.h"

namespace rty::app {

/// A card's description: its status, and what it needs.
/// @param c The card.
/// @return "181 MB download · needs 0.9 GB of graphics memory".
static std::wstring card_text(const ModelCard& c) { return c.needs.empty() ? c.status : c.status + L" · " + c.needs; }

ModelPage::ModelPage(HINSTANCE inst, HWND parent, const Fonts& fonts, const Palette& palette, PluginPage& input,
                     Cards cards, const std::wstring& engine, std::function<void(const std::string&)> go)
    : view_(inst, parent, fonts, palette), input_(input), cards_(std::move(cards)) {
    view_.group(L"Model");
    for (auto& c : cards_()) {
        Page::RowId row = view_.row(c.title, card_text(c));
        std::string value = c.value;
        HWND radio = view_.add_radio(row, false, [this, value] {
            std::string why;
            input_.set("model", value, why);
        });
        shown_.push_back({c.value, row, radio});
    }
    if (!engine.empty()) {
        view_.group(L"Speed and graphics card");
        Page::RowId row = view_.row(engine + L" settings", L"Which graphics card it uses, and how much it leaves free");
        view_.add_link(row, [go, engine] { go(narrow(engine)); });
    }
    refresh();
}

void ModelPage::refresh() {
    std::string picked;
    input_.get("model", picked);
    std::vector<ModelCard> now = cards_();
    for (auto& s : shown_) {
        if (s.value == picked) view_.set_radio(s.radio);
        for (auto& c : now)
            if (c.value == s.value) view_.set_description(s.row, card_text(c));
    }
    bool any = false;
    for (auto& s : shown_) any |= s.value == picked;
    if (!any)  // a model chosen elsewhere that has no card (a file put there by hand): none picked
        for (auto& s : shown_) SendMessageW(s.radio, BM_SETCHECK, BST_UNCHECKED, 0);
}

}  // namespace rty::app
