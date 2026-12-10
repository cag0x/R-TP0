#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "rty/core/render.h"
#include "rty/outputs/output.h"

namespace rty::outputs {

// What the subtitle shows: the newest whole sentences, each starting a line, then the line still being heard. Text is
// only ever removed a whole sentence at a time. A sentence ends at . ! ? or …; text after the last end stays open, and
// the next final result continues it.
class SubtitleText {
public:
    explicit SubtitleText(int keep = 2) : keep_(keep) {}
    void set_keep(int keep) { keep_ = keep; }  // applied at the next result
    bool apply(const models::Result& r);       // true if the text changed
    bool drop_oldest();                        // removes the oldest sentence; true if anything went
    bool empty() const { return sentences_.empty() && partial_.empty(); }
    std::string text() const;  // UTF-8; '\n' starts a paragraph

private:
    struct Sentence {
        std::string text;
        bool open;       // no end punctuation yet: the next final text continues it
        bool paragraph;  // starts a new paragraph
    };
    std::vector<Sentence> sentences_;
    std::string partial_;
    bool paragraph_pending_ = false;
    int keep_;
};

// The built-in output: the subtitle window. Call tick() regularly (UI thread) for the linger time-out.
class OnScreenOutput : public Output {
public:
    using Clock = std::function<int64_t()>;  // milliseconds; steady
    OnScreenOutput(std::function<void(const std::string& text)> show, std::function<void(bool)> set_visible,
                   const render::Style& style, Clock now = nullptr);
    bool start() override;
    void on_result(const models::Result& r) override;
    void stop() override;
    void tick();

private:
    SubtitleText text_;
    std::function<void(const std::string&)> show_;
    std::function<void(bool)> set_visible_;
    const render::Style& style_;
    Clock now_;
    int64_t last_change_ = 0;
};

}  // namespace rty::outputs
