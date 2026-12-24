// Unit test for gluing the texts of overlapping clips.
#include "rty/core/glue.h"
#include "rty_test.h"

using rty::text::drop_overlap;

static void test_drops_repeated_words() {
    ASSERT_STR("ask not what", drop_overlap("So my fellow Americans.", "Americans, ask not what"));
}
static void test_longest_run_wins() {
    ASSERT_STR("your country", drop_overlap("what you can do for", "can do for your country"));
}
static void test_case_and_punctuation_ignored() { ASSERT_STR("what your", drop_overlap("ask NOT!", "not, what your")); }
static void test_no_overlap_unchanged() { ASSERT_STR("general kenobi", drop_overlap("hello there", "general kenobi")); }
static void test_all_repeated_empty() { ASSERT_STR("", drop_overlap("one two three", "two three")); }
static void test_empty_previous() { ASSERT_STR("hello", drop_overlap("", "hello")); }
static void test_only_up_to_max_words() { ASSERT_STR("a b c d e", drop_overlap("a b c d", "a b c d e", 2)); }
static void test_utf8_words_as_they_are() { ASSERT_STR("au lait", drop_overlap("naïve café", "café au lait")); }
static void test_punctuation_tokens_skipped() { ASSERT_STR("right", drop_overlap("it's done -", "- done right")); }
static void test_alike_words_match() {
    ASSERT_STR("into effect", drop_overlap("and to carry that desire.", "that design into effect"));
}
static void test_short_words_must_be_equal() { ASSERT_STR("Please recite", drop_overlap("Let's", "Please recite")); }
static void test_misheard_last_word_skipped() {
    ASSERT_STR("and insolently", drop_overlap("stared rudely at", "stared rudely and insolently"));
}
static void test_skip_needs_two_words() {
    ASSERT_STR("Signal decoded.", drop_overlap("Signal received", "Signal decoded."));
}
// How unsure a growing clip's text is (issue #16): how much of it is new since the update before.
static void test_unsure_is_what_changed() {
    rty::text::Gluer g;
    TEST_ASSERT_EQUAL(255, g.unsure("We could take"));  // a clip's first update
    TEST_ASSERT_EQUAL(1, g.unsure("we could, take"));   // the same but for case and punctuation
    TEST_ASSERT_EQUAL(128, g.unsure("We could take the old road"));
    TEST_ASSERT_EQUAL(0, g.unsure("..."));  // nothing to be unsure of
    TEST_ASSERT_EQUAL(43, g.unsure("We should take the old road"));
    TEST_ASSERT_EQUAL(255, g.unsure("Nobody knows"));
    g.add("Nobody knows", false);
    TEST_ASSERT_EQUAL(255, g.unsure("Nobody knows"));  // the next clip starts over
}

// Letters, not bytes (issue #221): kana all start with the same bytes, Cyrillic letters are two bytes each.
static void test_letters_not_bytes() {
    ASSERT_STR("あしたはあめがふるでしょう", drop_overlap("きょうはいいてんきですね", "あしたはあめがふるでしょう"));
    ASSERT_STR("на столе", drop_overlap("он не", "на столе"));
    ASSERT_STR("went home", drop_overlap("and then he", "He went home"));
    ASSERT_STR("столе", drop_overlap("книга на", "на столе"));
}

RTY_TESTS(RUN_TEST(test_drops_repeated_words); RUN_TEST(test_letters_not_bytes); RUN_TEST(test_longest_run_wins);
          RUN_TEST(test_case_and_punctuation_ignored); RUN_TEST(test_no_overlap_unchanged);
          RUN_TEST(test_all_repeated_empty); RUN_TEST(test_empty_previous); RUN_TEST(test_only_up_to_max_words);
          RUN_TEST(test_utf8_words_as_they_are); RUN_TEST(test_punctuation_tokens_skipped);
          RUN_TEST(test_alike_words_match); RUN_TEST(test_short_words_must_be_equal);
          RUN_TEST(test_misheard_last_word_skipped); RUN_TEST(test_skip_needs_two_words);
          RUN_TEST(test_unsure_is_what_changed);)
