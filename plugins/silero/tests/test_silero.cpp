// What the voice detector calls speech, with its real model and whisper.cpp's JFK sample (#65, #173).
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../detector.h"
#include "rty_test.h"

using rty::silero::VoiceDetector;

// jfk.wav, 16-bit 16 kHz mono, built in: the test's folder may be far from the checkout.
asm(".section .rdata,\"dr\"\n"
    "jfk:\n"
    ".incbin \"" JFK_WAV
    "\"\n"
    "jfk_end:\n"
    ".text\n");
extern "C" const char jfk[], jfk_end[];

// The talk, `gain` times as loud.
static std::vector<float> talk(float gain) {
    std::vector<float> s;
    for (const char* p = jfk + 78; p + 1 < jfk_end; p += 2) {  // 78: this file's header
        short v;
        std::memcpy(&v, p, 2);
        s.push_back((float)v / 32768 * gain);
    }
    return s;
}

static const rty::logging::Logger g_log("test");

// The share of 20 ms cells called speech, fed in 10 ms pieces as the capture does.
static float speech(const std::vector<float>& audio, int sure = 50, size_t* cells = nullptr) {
    VoiceDetector d(g_log);
    TEST_ASSERT_TRUE(d.loaded());
    d.set_sure(sure);
    d.reset(20);
    std::vector<float> out;
    for (size_t at = 0; at < audio.size(); at += 160)
        d.feed(audio.data() + at, std::min<size_t>(160, audio.size() - at), out);
    if (cells) *cells = out.size();
    size_t yes = 0;
    for (float p : out) yes += p >= 0.5f;
    return out.empty() ? 0 : (float)yes / (float)out.size();
}

// JFK speaks through most of the sample's 11 s.
// Measured: 0.67 of the cells at full level, 0.65 at -20 dB, 0.63 at -30 dB, 0.37 at -40 dB, none at -50 dB.
static void test_a_talk_is_speech() { TEST_ASSERT_GREATER_THAN_FLOAT(0.6f, speech(talk(1))); }
static void test_so_is_a_quiet_one() { TEST_ASSERT_GREATER_THAN_FLOAT(0.55f, speech(talk(0.03f))); }  // -30 dB

// Under steady loud noise, as loud as the voice, the voice is still heard: what loudness alone missed (#173).
static void test_a_talk_under_noise() {
    std::vector<float> s = talk(1);
    srand(1);
    for (auto& v : s) v += 0.1f * ((float)rand() / RAND_MAX - 0.5f);
    TEST_ASSERT_GREATER_THAN_FLOAT(0.5f, speech(s));
}

static void test_noise_is_not() {
    std::vector<float> silence(32000), hiss(32000), clicks(32000);
    srand(1);
    for (auto& v : hiss) v = 0.05f * ((float)rand() / RAND_MAX - 0.5f);
    for (size_t i = 4000; i < clicks.size(); i += 8000)
        for (size_t j = 0; j < 80; ++j) clicks[i + j] = 0.3f * ((float)rand() / RAND_MAX - 0.5f);
    TEST_ASSERT_EQUAL_FLOAT(0, speech(silence));
    TEST_ASSERT_LESS_THAN_FLOAT(0.05f, speech(hiss));
    TEST_ASSERT_LESS_THAN_FLOAT(0.05f, speech(clicks));
}

// One answer per cell whose middle was heard, in order; a window not yet whole waits for more audio.
static void test_one_answer_per_cell() {
    size_t cells = 0;
    speech(std::vector<float>(16000), 50, &cells);  // 1 s: 31 windows of 32 ms = 992 ms, so the cells up to 980 ms
    TEST_ASSERT_EQUAL(50, cells);
}

// Lower "sure" calls more speech, never less.
static void test_sure_moves_the_limit() {
    std::vector<float> quiet = talk(0.01f);  // -40 dB: Silero is unsure there
    TEST_ASSERT_GREATER_OR_EQUAL_FLOAT(speech(quiet, 90), speech(quiet, 50));
    TEST_ASSERT_GREATER_OR_EQUAL_FLOAT(speech(quiet, 50), speech(quiet, 10));
    TEST_ASSERT_TRUE(speech(quiet, 10) > speech(quiet, 90));
}

RTY_TESTS(RUN_TEST(test_a_talk_is_speech); RUN_TEST(test_so_is_a_quiet_one); RUN_TEST(test_a_talk_under_noise);
          RUN_TEST(test_noise_is_not); RUN_TEST(test_one_answer_per_cell); RUN_TEST(test_sure_moves_the_limit);)
