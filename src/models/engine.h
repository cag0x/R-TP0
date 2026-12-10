#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rty::models {

enum ResultFlags : uint32_t {
    RESULT_PARTIAL = 1u << 0,        // text may still change: replaces the previous partial line
    RESULT_FINAL = 1u << 1,          // text is settled: commit it
    RESULT_CLEAR = 1u << 2,          // clear the subtitle (e.g. long silence)
    RESULT_NEW_PARAGRAPH = 1u << 3,  // start a new paragraph (uses the paragraph spacing setting)
    // bits 4-15: reserved for the core
    // bits 16-31: engine-specific, ignored by the core, logged
};

struct Result {
    std::string text;  // UTF-8, ready to print
    uint32_t flags = 0;
    std::string language;              // detected source language ("ja", "de"...), empty if unknown
    float confidence = -1;             // 0..1, -1 if unknown
    int64_t start_ms = 0, end_ms = 0;  // position in the audio stream
    std::string data;                  // reserved: free-form engine data, logged, never shown
};

// One entry of an engine plugin's model catalog. Plain strings so a plugin can keep its catalog in a static table.
struct ModelInfo {
    const char* name;
    const char* url;
    const char* sha256;
    const char* license;
    uint64_t download_bytes, vram_bytes;
};

// The texts of one call's results, joined with spaces.
inline std::string join_text(const std::vector<Result>& results) {
    std::string text;
    for (auto& r : results) text += (text.empty() ? "" : " ") + r.text;
    return text;
}

class Engine {
public:
    virtual ~Engine() = default;
    virtual bool load(const std::wstring& model_path) = 0;  // false: the reason is logged
    // 16 kHz mono samples in; any results so far appended to out.
    virtual void process(const float* samples, size_t count, std::vector<Result>& out) = 0;
};

}  // namespace rty::models
