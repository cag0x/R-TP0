#pragma once
#include <functional>
#include <string>
#include "outputs/output.h"

namespace rty::outputs {

// What the subtitle shows, built from engine results: settled text, then the line still being heard.
class SubtitleText {
public:
    // Applies a result's flags and text; true if the text changed.
    bool apply(const models::Result& r);
    std::string text() const;  // UTF-8; '\n' starts a paragraph

    // shortcut: trims by bytes and paragraphs, not by what fits on screen; measure with the renderer if it shows.
    static constexpr size_t MAX_BYTES = 240;
    static constexpr int MAX_PARAGRAPHS = 2;

private:
    void trim();
    std::string committed_, partial_;
    bool paragraph_pending_ = false;
};

// The built-in output: the subtitle window.
class OnScreenOutput : public Output {
public:
    OnScreenOutput(std::function<void(const std::string& text)> show, std::function<void(bool)> set_visible)
        : show_(std::move(show)), set_visible_(std::move(set_visible)) {}
    bool start() override;
    void on_result(const models::Result& r) override;
    void stop() override;

private:
    SubtitleText text_;
    std::function<void(const std::string&)> show_;
    std::function<void(bool)> set_visible_;
};

}  // namespace rty::outputs
