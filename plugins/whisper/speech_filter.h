#pragma once
/// @file
/// Which of whisper's segments are speech: the rule the whisper plugin uses to drop the rest. Header-only and free of
/// whisper.cpp, so plugins/whisper/tests can test it without a model or a GPU.
#include <algorithm>
#include <cctype>
#include <string>

namespace rty::whisper {

/// @addtogroup plugin_whisper
/// @{

/// Whether a segment's text is a sound tag rather than words: one bracketed or starred tag such as `[BLANK_AUDIO]`,
/// `(laughing)` or `*laughs*`, or text without a single letter or digit (`-`, `...`).
/// @param text The segment's text, leading spaces already removed.
/// @return True if the text is a tag or has no word in it.
inline bool is_sound_tag(const std::string& text) {
    bool tag = text.size() >= 2 &&
               ((text.front() == '[' || text.front() == '(') && (text.back() == ']' || text.back() == ')') &&
                    text.find_first_of("])") == text.size() - 1 ||
                text.front() == '*' && text.back() == '*' && text.find('*', 1) == text.size() - 1);
    return tag || std::none_of(text.begin(), text.end(), [](char c) {
               return std::isalnum((unsigned char)c) || (unsigned char)c >= 0x80;  // UTF-8 letters count
           });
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
