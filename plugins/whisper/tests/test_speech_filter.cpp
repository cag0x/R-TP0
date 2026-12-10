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
}
static void test_words_are_speech() {
    for (const char* s : {"Hello there.", "ça va", "Привет", "42", "[1] and [2]", "(a) b", "*a* b"})
        TEST_ASSERT_FALSE_MESSAGE(is_sound_tag(s), s);
}
static void test_unsure_silence_dropped() { TEST_ASSERT_TRUE(not_speech("Thank you.", 0.9f, 0.6f, -1.5)); }
static void test_sure_words_kept() { TEST_ASSERT_FALSE(not_speech("Thank you.", 0.9f, 0.6f, -0.3)); }
static void test_low_chance_kept() { TEST_ASSERT_FALSE(not_speech("Thank you.", 0.2f, 0.6f, -1.5)); }
static void test_empty_dropped() { TEST_ASSERT_TRUE(not_speech("", 0.0f, 0.6f, 0.0)); }

RTY_TESTS(RUN_TEST(test_bracket_tags); RUN_TEST(test_star_tags); RUN_TEST(test_wordless_text);
          RUN_TEST(test_words_are_speech); RUN_TEST(test_unsure_silence_dropped); RUN_TEST(test_sure_words_kept);
          RUN_TEST(test_low_chance_kept); RUN_TEST(test_empty_dropped);)
