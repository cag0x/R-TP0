/// @file
/// Implementation of rty/app/model_page.h.
/// @ingroup app
#include "rty/app/model_page.h"
#include <cwchar>
#include "rty/core/utf8.h"

namespace rty::app {

std::wstring size_text(uint64_t bytes) {
    wchar_t text[32];
    const double MiB = 1024.0 * 1024.0, GiB = MiB * 1024.0;
    if ((double)bytes >= GiB)
        swprintf(text, 32, L"%.1f GB", (double)bytes / GiB);
    else
        swprintf(text, 32, L"%.0f MB", (double)bytes / MiB);
    return text;
}

ModelCards::ModelCards(std::vector<ModelCard> models, ModelSource source, std::function<PluginPage*()> input)
    : models_(std::move(models)), source_(std::move(source)), input_(std::move(input)) {}

bool ModelCards::has_more() const {
    for (auto& m : models_)
        if (m.title.empty()) return true;
    return false;
}

std::wstring ModelCards::describe(const ModelCard& m) const {
    std::wstring status = source_.status ? source_.status(m.name) : L"";
    return m.description.empty() ? status : m.description + L"\n" + status;
}

void ModelCards::add(Page& view, bool advanced) {
    view_ = &view;
    if (advanced && !has_more()) return;
    if (!advanced)  // greta, D8
        view.intro(
            L"The model turns speech into text. Bigger models make fewer mistakes but need a stronger "
            L"graphics card");
    view.group(advanced ? L"More models" : L"Model", advanced);
    for (auto& m : models_) {
        if (m.title.empty() != advanced) continue;
        std::wstring title = advanced ? widen(m.name) : m.title;
        Page::RowId row = view.row(title, describe(m));
        std::string name = m.name;
        HWND radio = view.add_radio(row, false, [this, name] {
            PluginPage* input = input_();
            std::string why;
            if (input && source_.choice) input->set("model", source_.choice(name), why);
        });
        if (m.recommended) view.add_pill(row, L"Recommended", true);  // as the first run shows it
        shown_.push_back({&m, row, radio});
    }
}

void ModelCards::refresh() {
    if (!view_) return;
    std::string picked;
    if (PluginPage* input = input_()) input->get("model", picked);
    for (auto& s : shown_) {
        // The titled cards and More models are two radio sets: the picked one is checked, every other one not.
        bool on = source_.choice && !picked.empty() && source_.choice(s.model->name) == picked;
        SendMessageW(s.radio, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
        InvalidateRect(s.radio, nullptr, TRUE);
        view_->set_description(s.row, describe(*s.model));
    }
}

}  // namespace rty::app
