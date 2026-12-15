#pragma once
/// @file
/// The interface of engine plugins: audio in, text out.
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rty::models {

/// @addtogroup plugin_api
/// @{

/// What a result means for the subtitle; Result::flags holds any of them.
enum ResultFlags : uint32_t {
    RESULT_PARTIAL = 1u << 0,        ///< text may still change: replaces the previous partial line
    RESULT_FINAL = 1u << 1,          ///< text is settled: commit it
    RESULT_CLEAR = 1u << 2,          ///< clear the subtitle (e.g. long silence)
    RESULT_NEW_PARAGRAPH = 1u << 3,  ///< start a new paragraph (uses the paragraph spacing setting)
    // bits 4-15: reserved for the core
    // bits 16-31: engine-specific, ignored by the core, logged
};

/// One piece of text from an engine.
struct Result {
    std::string text;       ///< UTF-8, ready to print
    uint32_t flags = 0;     ///< ResultFlags
    std::string language;   ///< detected source language ("ja", "de"...), empty if unknown
    float confidence = -1;  ///< 0..1, -1 if unknown
    int64_t start_ms = 0;   ///< where it starts in the audio stream
    int64_t end_ms = 0;     ///< where it ends in the audio stream
    std::string data;       ///< reserved: free-form engine data, logged, never shown
};

/// One entry of an engine plugin's model catalog. Plain strings so a plugin can keep its catalog in a static table.
struct ModelInfo {
    const char* name;         ///< what the app shows, e.g. "base-q5_1"
    const char* url;          ///< where to download it (HTTPS)
    const char* sha256;       ///< the file's SHA-256, lowercase hex: checked after the download
    const char* license;      ///< the model's license, an SPDX id
    uint64_t download_bytes;  ///< the file's size
    uint64_t vram_bytes;      ///< about how much GPU memory it takes when loaded
    /// Its name for users ("Balanced"), on a card of its own; nullptr: one of "More models", shown by @ref name.
    const char* title = nullptr;
    const char* description = nullptr;  ///< the line under the title ("Good for most games and videos")
    bool recommended = false;           ///< the one to pick when unsure; one per catalog
};

/// The texts of one call's results, joined with spaces.
/// @param results The results.
/// @return Their texts, in order.
inline std::string join_text(const std::vector<Result>& results) {
    std::string text;
    for (auto& r : results) text += (text.empty() ? "" : " ") + r.text;
    return text;
}

/// An engine plugin's object: turns speech into text.
class Engine {
public:
    virtual ~Engine() = default;
    /// Loads a model; called before any process(), on any thread.
    /// @param model_path The model file.
    /// @return False if it can't be loaded; the reason is logged.
    virtual bool load(const std::wstring& model_path) = 0;
    /// Transcribes or translates a clip of speech.
    /// @param samples 16 kHz mono samples.
    /// @param count How many.
    /// @param out Any results so far are appended here.
    virtual void process(const float* samples, size_t count, std::vector<Result>& out) = 0;
};

/// @}

}  // namespace rty::models
