/// @file
/// Implementation of rty/bench/prompt.h.
/// @ingroup bench
#include "rty/bench/prompt.h"
#include <algorithm>

namespace rty::bench {

static const std::string TEXT = "{text}";      ///< the gap for a sentence
static const std::string ANSWER = "{answer}";  ///< the gap for its answer

/// Cuts a text at the one place where a marker stands.
/// @param rest The text; gets what's after the marker.
/// @param marker The marker.
/// @param head Gets what's before it.
/// @return False if the marker isn't there; nothing changes then.
static bool cut(std::string& rest, const std::string& marker, std::string& head) {
    size_t at = rest.find(marker);
    if (at == std::string::npos) return false;
    head = rest.substr(0, at);
    rest = rest.substr(at + marker.size());
    return true;
}

/// A piece of the file with its gaps filled.
/// @param piece The piece.
/// @param turn What goes into the gaps.
/// @return It, filled.
static std::string filled(const std::string& piece, const Turn& turn) {
    std::string out;
    for (size_t at = 0; at < piece.size();) {
        size_t text = piece.find(TEXT, at), answer = piece.find(ANSWER, at), gap = std::min(text, answer);
        out += piece.substr(at, gap - at);  // to the end if there's no gap left
        if (gap == std::string::npos) break;
        out += gap == text ? turn.text : turn.answer;
        at = gap + (gap == text ? TEXT : ANSWER).size();
    }
    return out;
}

bool Prompt::parse(std::string file, std::string& why) {
    if (file.rfind("\xEF\xBB\xBF", 0) == 0) file.erase(0, 3);  // the mark some Windows editors begin a file with
    file.erase(std::remove(file.begin(), file.end(), '\r'), file.end());
    if (!file.empty() && file.back() == '\n') file.pop_back();
    head_.clear(), open_.clear(), each_.clear(), close_.clear();
    bool block = cut(file, "{before}", head_), each = cut(file, "{each}", block ? open_ : head_);
    if ((each && !cut(file, "{/each}", each_)) || (block && !(each && cut(file, "{/before}", close_))))
        return why = "the prompt needs {before} {each} {/each} {/before} in this order, or {each} {/each} alone", false;
    tail_ = file;
    for (const char* marker : {"{before}", "{each}", "{/each}", "{/before}"})
        for (auto* part : {&head_, &open_, &each_, &close_, &tail_})
            if (part->find(marker) != std::string::npos)
                return why = std::string("the prompt has a ") + marker + " too many, or in the wrong place", false;
    if (tail_.find(TEXT) == std::string::npos) return why = "the prompt has no {text} for the sentence itself", false;
    for (auto* part : {&head_, &open_, &close_, &tail_})
        if (part->find(ANSWER) != std::string::npos || (part != &tail_ && part->find(TEXT) != std::string::npos))
            return why = "in the prompt, {answer} belongs between {each} and {/each}, and {text} there or after it",
                   false;
    return true;
}

std::string Prompt::fill(const std::deque<Turn>& before, const std::string& text) const {
    std::string out = head_;
    if (!before.empty()) {
        out += open_;
        for (auto& turn : before) out += filled(each_, turn);
        out += close_;
    }
    return out + filled(tail_, {text, ""});
}

}  // namespace rty::bench
