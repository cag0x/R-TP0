// Unit test for the chatbox plugin's rules (chatbox.h): what fits, the packet, and when a message goes out.
#include "../chatbox.h"
#include "rty_test.h"

using namespace rty;
using rty::vrchat::Chatbox;
using rty::vrchat::fit;

static models::Result final_text(const std::string& text) {
    models::Result r;
    r.flags = models::RESULT_FINAL;
    r.text = text;
    return r;
}

static void test_fit_keeps_newest_whole_lines() {
    ASSERT_STR("", fit(""));
    ASSERT_STR("One.\nTwo.", fit("One.\nTwo."));
    ASSERT_STR("Two.", fit("One.\nTwo.", 8));  // "One.\nTwo." is 9: the oldest line goes whole
}
static void test_fit_cuts_a_long_line_at_a_word() {
    ASSERT_STR("…three four", fit("one two three four", 12));
    std::string s = fit(std::string(200, 'a') + " end");
    TEST_ASSERT_EQUAL(144 + 2, s.size());  // "…" is 3 bytes in UTF-8 but one unit for VRChat
}
static void test_fit_counts_utf16_and_keeps_pairs_whole() {
    ASSERT_STR("éé", fit("éé", 2));                     // é: 2 bytes, 1 unit
    ASSERT_STR("…\U0001F600", fit("ab\U0001F600", 3));  // 😀: 2 units, never split
}
static void test_packet_bytes() {
    std::string want("/chatbox/input\0\0,sTF\0\0\0\0hi\0\0", 28);
    TEST_ASSERT_TRUE(rty::vrchat::chatbox_packet("hi", true, false) == want);
    TEST_ASSERT_EQUAL(32, rty::vrchat::chatbox_packet("four", false, true).size());  // 4 chars + a full NUL word
}
static void test_sends_at_once_then_newest_after_interval() {
    Chatbox box;
    box.on_result(final_text("One."), 2, 0);
    ASSERT_STR("One.", box.poll(0, 0, 1500));
    box.on_result(final_text("Two."), 2, 100);
    box.on_result(final_text("Three."), 2, 200);
    ASSERT_STR("", box.poll(1000, 0, 1500));  // too soon: it waits, not queued
    ASSERT_STR("Two.\nThree.", box.poll(1500, 0, 1500));
}
// Late text, said before listening stopped (#175), is never sent: nothing new appears after Stop.
static void test_late_text_isnt_sent() {
    Chatbox box;
    models::Result late = final_text("Said before Stop.");
    late.flags |= models::RESULT_LATE;
    box.on_result(late, 2, 0);
    ASSERT_STR("", box.poll(0, 0, 1500));
}
// A clip that came to nothing ends too: the next one gets its sound.
static void test_sound_after_a_clip_without_words() {
    Chatbox box;
    models::Result update;
    update.flags = models::RESULT_PARTIAL;
    update.text = "Thank you.";
    box.on_result(update, 2, 0);
    TEST_ASSERT_TRUE(!box.poll(0, 0, 1500).empty() && box.first());
    update.text = "";
    box.on_result(update, 2, 1000);
    update.text = "Hello";
    box.on_result(update, 2, 2000);
    TEST_ASSERT_TRUE(!box.poll(2000, 0, 1500).empty() && box.first());
    update.text = "Hello there";
    box.on_result(update, 2, 4000);
    TEST_ASSERT_TRUE(!box.poll(4000, 0, 1500).empty() && !box.first());
}
// Text comes every second while someone talks: no more messages than the interval allows, one sound for all of them.
static void test_updates_dont_flood() {
    Chatbox box;
    models::Result update;
    update.flags = models::RESULT_PARTIAL;
    int sent = 0, sounds = 0;
    std::string last;
    auto poll = [&](int64_t now) {
        std::string text = box.poll(now, 3000, 1500);
        if (text.empty()) return;
        ++sent;
        sounds += box.first();
        last = text;
    };
    for (int64_t now = 0; now < 20000; now += 50) {  // as the plugin's thread
        if (now % 1000 == 0) {
            update.text += update.text.empty() ? "word" : " word";
            box.on_result(update, 2, now);
        }
        poll(now);
    }
    TEST_ASSERT_LESS_OR_EQUAL(20000 / 1500 + 1, sent);
    TEST_ASSERT_GREATER_THAN(8, sent);
    TEST_ASSERT_EQUAL(1, sounds);
    box.on_result(final_text("All of it."), 2, 20000);
    for (int64_t now = 20000; now < 21600; now += 50) poll(now);
    ASSERT_STR("All of it.", last);
    TEST_ASSERT_EQUAL(1, sounds);  // the same clip
    box.on_result(final_text("Next."), 2, 22000);
    for (int64_t now = 22000; now < 23600; now += 50) poll(now);
    TEST_ASSERT_EQUAL(2, sounds);
}
static void test_nothing_new_sends_nothing() {
    Chatbox box;
    ASSERT_STR("", box.poll(0, 0, 1500));  // never an empty box
    box.on_result(final_text("Hi."), 2, 0);
    ASSERT_STR("Hi.", box.poll(0, 0, 1500));
    box.on_result(final_text(""), 2, 2000);
    ASSERT_STR("", box.poll(2000, 0, 1500));
}
static void test_lingers_like_the_subtitle() {
    Chatbox box;
    box.on_result(final_text("One. Two."), 2, 0);
    ASSERT_STR("One.\nTwo.", box.poll(0, 3000, 1500));
    ASSERT_STR("Two.", box.poll(3000, 3000, 1500));  // the oldest sentence went, as on screen
    ASSERT_STR("", box.poll(6000, 3000, 1500));      // and the last: no empty box sent
}
static void test_starts_over_when_the_box_is_gone() {
    Chatbox box;
    box.on_result(final_text("Old."), 2, 0);
    ASSERT_STR("Old.", box.poll(0, 0, 1500));
    ASSERT_STR("", box.poll(rty::vrchat::GONE_MS, 0, 1500));  // gone: forget "Old."
    box.on_result(final_text("New."), 2, 6000);
    ASSERT_STR("New.", box.poll(6000, 0, 1500));
}

RTY_TESTS(RUN_TEST(test_fit_keeps_newest_whole_lines); RUN_TEST(test_fit_cuts_a_long_line_at_a_word);
          RUN_TEST(test_fit_counts_utf16_and_keeps_pairs_whole); RUN_TEST(test_packet_bytes);
          RUN_TEST(test_sends_at_once_then_newest_after_interval); RUN_TEST(test_nothing_new_sends_nothing);
          RUN_TEST(test_updates_dont_flood); RUN_TEST(test_sound_after_a_clip_without_words);
          RUN_TEST(test_late_text_isnt_sent); RUN_TEST(test_lingers_like_the_subtitle);
          RUN_TEST(test_starts_over_when_the_box_is_gone);)
