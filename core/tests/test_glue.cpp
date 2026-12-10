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
static void test_only_up_to_max_words() { ASSERT_STR("a b c d e", drop_overlap("a b c d", "a b c d e", 3)); }
static void test_utf8_words_as_they_are() { ASSERT_STR("au lait", drop_overlap("naïve café", "café au lait")); }
static void test_punctuation_tokens_skipped() { ASSERT_STR("right", drop_overlap("it's done -", "- done right")); }

RTY_TESTS(RUN_TEST(test_drops_repeated_words); RUN_TEST(test_longest_run_wins);
          RUN_TEST(test_case_and_punctuation_ignored); RUN_TEST(test_no_overlap_unchanged);
          RUN_TEST(test_all_repeated_empty); RUN_TEST(test_empty_previous); RUN_TEST(test_only_up_to_max_words);
          RUN_TEST(test_utf8_words_as_they_are); RUN_TEST(test_punctuation_tokens_skipped);)
