#include "outputs/on_screen.h"

namespace rty::outputs {

using namespace models;

bool SubtitleText::apply(const Result& r) {
    std::string before = text();
    if (r.flags & RESULT_CLEAR) {
        committed_.clear();
        partial_.clear();
        paragraph_pending_ = false;
    }
    if (r.flags & RESULT_NEW_PARAGRAPH) paragraph_pending_ = !committed_.empty();
    if (r.flags & RESULT_PARTIAL) {
        partial_ = r.text;
    } else if (!r.text.empty()) {  // final, or no flag: settled
        if (paragraph_pending_) committed_ += '\n';
        else if (!committed_.empty()) committed_ += ' ';
        committed_ += r.text;
        partial_.clear();
        paragraph_pending_ = false;
        trim();
    }
    return text() != before;
}

std::string SubtitleText::text() const {
    if (partial_.empty()) return committed_;
    if (committed_.empty()) return partial_;
    return committed_ + (paragraph_pending_ ? '\n' : ' ') + partial_;
}

void SubtitleText::trim() {
    int paragraphs = 1;
    for (size_t i = committed_.size(); i-- > 0;)
        if (committed_[i] == '\n' && ++paragraphs > MAX_PARAGRAPHS) {
            committed_.erase(0, i + 1);
            break;
        }
    if (committed_.size() <= MAX_BYTES) return;
    size_t cut = committed_.size() - MAX_BYTES;
    size_t space = committed_.find_first_of(" \n", cut);  // whole words, and never inside a UTF-8 character
    committed_.erase(0, space == std::string::npos ? committed_.size() : space + 1);
}

bool OnScreenOutput::start() {
    set_visible_(true);
    return true;
}

void OnScreenOutput::on_result(const Result& r) {
    if (text_.apply(r)) show_(text_.text());
}

void OnScreenOutput::stop() { set_visible_(false); }

}  // namespace rty::outputs
