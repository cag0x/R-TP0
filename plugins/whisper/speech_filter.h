#pragma once
/// @file
/// Which of whisper's segments are speech: the rule the whisper plugin uses to drop the rest. Header-only and free of
/// whisper.cpp, so plugins/whisper/tests can test it without a model or a GPU.
#include <cctype>
#include <cstdint>
#include <string>

namespace rty::whisper {

/// @addtogroup plugin_whisper
/// @{

/// Whether a character can be part of a word: an ASCII letter or digit, or any other character outside the
/// punctuation, symbol and emoji blocks (`…`, `—`, `。`, `♪`, `🎵`), so every script's letters and digits count.
/// shortcut: blocks, not Unicode's categories; a mark outside them counts as a letter. Use a Unicode table if one
/// slips through.
/// @param c A code point.
/// @return True if it is a letter or digit.
inline bool is_word_char(uint32_t c) {
    if (c < 0x80) return std::isalnum((int)c) != 0;
    static const uint32_t MARKS[][2] = {
        {0xA0, 0xA9},     {0xAB, 0xB4},     {0xB6, 0xB9},     {0xBB, 0xBF},       {0xD7, 0xD7},      {0xF7, 0xF7},
        {0x60C, 0x60C},   {0x61B, 0x61F},   {0x66A, 0x66D},   {0x6D4, 0x6D4},     {0x964, 0x965},    {0x2000, 0x2BFF},
        {0x2E00, 0x2E7F}, {0x3000, 0x3004}, {0x3008, 0x3020}, {0x30FB, 0x30FB},   {0xFE00, 0xFE6F},  {0xFF01, 0xFF0F},
        {0xFF1A, 0xFF20}, {0xFF3B, 0xFF40}, {0xFF5B, 0xFF65}, {0x1D100, 0x1D1FF}, {0x1F000, 0x1FAFF}};
    for (auto& m : MARKS)
        if (c >= m[0] && c <= m[1]) return false;
    return true;
}

/// Whether a segment's text is a sound tag rather than words: one bracketed or starred tag such as `[BLANK_AUDIO]`,
/// `(laughing)` or `*laughs*`, or text without a single letter or digit in any script (`-`, `...`, `…`, `♪`, #228).
/// @param text The segment's text, leading spaces already removed.
/// @return True if the text is a tag or has no word in it.
inline bool is_sound_tag(const std::string& text) {
    bool tag = text.size() >= 2 &&
               (((text.front() == '[' || text.front() == '(') && (text.back() == ']' || text.back() == ')') &&
                 text.find_first_of("])") == text.size() - 1) ||
                (text.front() == '*' && text.back() == '*' && text.find('*', 1) == text.size() - 1));
    if (tag) return true;
    for (size_t i = 0; i < text.size();) {  // UTF-8; a broken sequence counts as a letter
        const auto b = (unsigned char)text[i];
        const int n = b >= 0xF0 ? 4 : b >= 0xE0 ? 3 : b >= 0xC0 ? 2 : 1;
        if (b >= 0x80 && (n == 1 || b >= 0xF8 || i + n > text.size())) return false;
        uint32_t c = n == 1 ? b : b & (0x7Fu >> n);
        for (int k = 1; k < n && i + k < text.size(); ++k) c = c << 6 | ((unsigned char)text[i + k] & 0x3F);
        if (is_word_char(c)) return false;
        i += n;
    }
    return true;
}

/// Whether to drop a segment as not speech: empty, a sound tag, or OpenAI whisper's own rule, a high no-speech chance
/// *and* unsure words (mean token log-probability below -1). The chance alone is high for real speech in short clips.
/// @param text The segment's text, leading spaces already removed.
/// @param no_speech whisper's no-speech probability for the segment, 0 to 1.
/// @param no_speech_limit The no-speech probability above which unsure words are dropped, 0 to 1.
/// @param mean_logprob The mean natural-log probability of the segment's tokens.
/// @return True if the segment is not speech.
inline bool not_speech(const std::string& text, float no_speech, float no_speech_limit, double mean_logprob) {
    return text.empty() || is_sound_tag(text) || (no_speech > no_speech_limit && mean_logprob < -1.0);
}

/// @}

}  // namespace rty::whisper
