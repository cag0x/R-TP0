// Unit test for the whisper plugin's not-speech rule (speech_filter.h): no model, no GPU.
#include "../speech_filter.h"
#include "rty_test.h"

using rty::whisper::is_sound_tag;
using rty::whisper::not_speech;

static void test_bracket_tags() {
    TEST_ASSERT_TRUE(is_sound_tag("[BLANK_AUDIO]"));
    TEST_ASSERT_TRUE(is_sound_tag("(laughing)"));
    TEST_ASSERT_TRUE(is_sound_tag("[Music)"));  // whisper mixes its brackets
}
static void test_star_tags() { TEST_ASSERT_TRUE(is_sound_tag("*laughs*")); }
static void test_wordless_text() {
    for (const char* s : {"-", "...", " ?!", ""}) TEST_ASSERT_TRUE_MESSAGE(is_sound_tag(s), s);
    // Marks of other scripts and symbols too (#228): ♪, ♪♪, …, —, 。, 、, «», 🎵, ¿?
    for (const char* s : {"\xE2\x99\xAA", "\xE2\x99\xAA\xE2\x99\xAA", "\xE2\x80\xA6", "\xE2\x80\x94", "\xE3\x80\x82",
                          "\xE3\x80\x81", "\xC2\xAB\xC2\xBB", "\xF0\x9F\x8E\xB5", "\xC2\xBF?"})
        TEST_ASSERT_TRUE_MESSAGE(is_sound_tag(s), s);
}
static void test_words_are_speech() {
    for (const char* s : {"Hello there.", "ça va", "Привет", "42", "[1] and [2]", "(a) b", "*a* b"})
        TEST_ASSERT_FALSE_MESSAGE(is_sound_tag(s), s);
    // Other scripts' letters and digits: 日本語, 한국어, مرحبا, ١٢٣, नमस्ते, ♪ la la ♪, "Ünal" with a broken byte
    for (const char* s : {"\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E", "\xED\x95\x9C\xEA\xB5\xAD\xEC\x96\xB4",
                          "\xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7", "\xD9\xA1\xD9\xA2\xD9\xA3",
                          "\xE0\xA4\xA8\xE0\xA4\xAE\xE0\xA4\xB8\xE0\xA5\x8D\xE0\xA4\xA4\xE0\xA5\x87",
                          "\xE2\x99\xAA la la \xE2\x99\xAA", "\xC3\x9Cnal", "\xFF"})
        TEST_ASSERT_FALSE_MESSAGE(is_sound_tag(s), s);
}
static void test_unsure_silence_dropped() { TEST_ASSERT_TRUE(not_speech("Thank you.", 0.9f, 0.6f, -1.5)); }
static void test_sure_words_kept() { TEST_ASSERT_FALSE(not_speech("Thank you.", 0.9f, 0.6f, -0.3)); }
static void test_low_chance_kept() { TEST_ASSERT_FALSE(not_speech("Thank you.", 0.2f, 0.6f, -1.5)); }
static void test_empty_dropped() { TEST_ASSERT_TRUE(not_speech("", 0.0f, 0.6f, 0.0)); }

RTY_TESTS(RUN_TEST(test_bracket_tags); RUN_TEST(test_star_tags); RUN_TEST(test_wordless_text);
          RUN_TEST(test_words_are_speech); RUN_TEST(test_unsure_silence_dropped); RUN_TEST(test_sure_words_kept);
          RUN_TEST(test_low_chance_kept); RUN_TEST(test_empty_dropped);)
