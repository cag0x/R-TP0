// The bench's prompt file (rty/bench/prompt.h): its gaps, the sentences before, and what's refused.
#include "rty/bench/prompt.h"
#include "rty_test.h"

using rty::bench::Prompt;

static std::string why_not(const std::string& file) {
    Prompt p;
    std::string why;
    return p.parse(file, why) ? "" : why;
}

static void test_fills_the_gaps() {
    Prompt p;
    std::string why;
    TEST_ASSERT_TRUE(p.parse("Translate.\r\n{each}<u>{text}<a>{answer}\n{/each}<u>{text}<a>\n\n", why));
    ASSERT_STR("Translate.\n<u>Merhaba.<a>\n", p.fill({}, "Merhaba."));  // only the file's last line break goes
    ASSERT_STR("Translate.\n<u>Bir.<a>One.\n<u>{answer}<a>{text}\n<u>\xC3\x9C\xC3\xA7.<a>\n",
               p.fill({{"Bir.", "One."}, {"{answer}", "{text}"}}, "\xC3\x9C\xC3\xA7."));  // a gap's text isn't a gap
}

static void test_block_needs_sentences_before() {
    Prompt p;
    std::string why;
    TEST_ASSERT_TRUE(
        p.parse("<u>{before}Earlier:\n{each}{text} = {answer}\n{/each}\n{/before}Translate: {text}<a>\n", why));
    ASSERT_STR("<u>Translate: Bir.<a>", p.fill({}, "Bir."));
    ASSERT_STR("<u>Earlier:\nBir. = One.\nIki. = Two.\n\nTranslate: Uc.<a>",
               p.fill({{"Bir.", "One."}, {"Iki.", "Two."}}, "Uc."));
}

static void test_without_context() {
    Prompt p;
    std::string why;
    TEST_ASSERT_TRUE(p.parse("\xEF\xBB\xBF{text} = ", why));  // the UTF-8 mark isn't part of the prompt
    ASSERT_STR("Bir. = ", p.fill({{"Before.", "Unused."}}, "Bir."));
}

static void test_refuses_bad_prompts() {
    TEST_ASSERT_NOT_EQUAL(0, why_not("").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("no gap").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("{each}{text}{/each}").size());  // the sentence itself is missing
    TEST_ASSERT_NOT_EQUAL(0, why_not("{each}{text}").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("{/each}{each}{text}").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("{each}{/each}{each}{/each}{text}").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("{text}{answer}").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("{before}no each{/before}{text}").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("{before}{each}{/each}{text}").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("{each}{before}{/before}{/each}{text}").size());
    TEST_ASSERT_NOT_EQUAL(0, why_not("{text}{each}{/each}{text}").size());
}

RTY_TESTS(RUN_TEST(test_fills_the_gaps); RUN_TEST(test_block_needs_sentences_before); RUN_TEST(test_without_context);
          RUN_TEST(test_refuses_bad_prompts);)
