// Unit test for the llama translator's prompts (as measured in #160) and the clean-up of its answers.
#include "prompt.h"
#include "rty_test.h"

using namespace rty::llama;

static void test_family() {
    TEST_ASSERT_TRUE(family_of("C:\\models\\gemma-4-E2B-it-Q4_K_M.gguf") == Family::Gemma4);
    TEST_ASSERT_TRUE(family_of("EuroLLM-9B-Instruct-Q4_K_M.gguf") == Family::ChatML);
    TEST_ASSERT_TRUE(family_of("Qwen3-8B-Q4_K_M.gguf") == Family::ChatML);
    TEST_ASSERT_TRUE(family_of("gemma-3-4b.gguf") == Family::Other);
    TEST_ASSERT_TRUE(family_of("Hy-MT3-1.8B-Q4_K_M.gguf") == Family::HyMT);
}

static void test_language_names() {
    ASSERT_STR("English", language_name("en"));
    ASSERT_STR("Japanese", language_name("ja"));
    ASSERT_STR("xx", language_name("xx"));  // unknown: the code itself
}

static void test_user_message_as_measured() {
    rty::models::TranslationRequest r{"Merhaba.", "tr", "en", {}};
    ASSERT_STR("Translate the following text into English. Answer with the English translation only.\n\nMerhaba.",
               user_message(r));
    r.before = {{"Bir.", "One."}, {"İki.", "Two."}};
    ASSERT_STR(
        "Earlier sentences and their translations, only for context:\nBir. = One.\nİki. = Two.\n\n"
        "Translate the following text into English. Answer with the English translation only.\n\nMerhaba.",
        user_message(r));
    r.target = "de";
    TEST_ASSERT_TRUE(user_message(r).find("into German. Answer with the German translation only.") !=
                     std::string::npos);
}

static void test_wrap() {
    ASSERT_STR("<|turn>user\nhi<turn|>\n<|turn>model\n", wrap(Family::Gemma4, "hi"));
    ASSERT_STR("<|im_start|>user\nhi<|im_end|>\n<|im_start|>assistant", wrap(Family::ChatML, "hi"));
    ASSERT_STR("<｜hy_User｜>hi<｜hy_Assistant｜>", wrap(Family::HyMT, "hi"));
    ASSERT_STR(
        "Translate the following text into English. Note that you should only output the translated result "
        "without any additional explanation:\n\nMerhaba.",
        user_message({"Merhaba.", "tr", "en", {}}, Family::HyMT));
}

static void test_clean() {
    ASSERT_STR("Hello.", clean("  Hello.\n"));
    ASSERT_STR("Hello.", clean("Translation: Hello."));
    ASSERT_STR("Hello.", clean("English translation: \"Hello.\""));
    ASSERT_STR("Hello.", clean("\xE2\x80\x9CHello.\xE2\x80\x9D"));
    ASSERT_STR("Hello.", clean("Hello.\n\nNote: this is informal."));     // what comes after a blank line goes
    ASSERT_STR("He said \"hi\" twice.", clean("He said \"hi\" twice."));  // quotes inside stay
    ASSERT_STR("\"Hi\" and \"bye\"", clean("\"Hi\" and \"bye\""));        // not one quote around all of it
    ASSERT_STR("Time: 5 o'clock.", clean("Time: 5 o'clock."));            // a colon that isn't a label
    ASSERT_STR("", clean(" \n "));
}

RTY_TESTS(RUN_TEST(test_family); RUN_TEST(test_language_names); RUN_TEST(test_user_message_as_measured);
          RUN_TEST(test_wrap); RUN_TEST(test_clean);)
