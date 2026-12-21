// Which language the talk is in, when a clip comes again and again while it grows (issue #16).
#include <vector>
#include "../language.h"
#include "rty_test.h"

using rty::whisper::LanguageAverage;

// A clip's audio: half a second of digital silence, as before most clips, then sound that no other clip has.
static std::vector<float> clip(int number, size_t seconds) {
    std::vector<float> s(8000, 0.0f);
    for (size_t i = 0; i < seconds * 16000; ++i) s.push_back((float)((i * 7919 + (size_t)number) % 1000) / 1000);
    return s;
}

static const std::vector<float> ENGLISH{0.95f, 0.02f}, UNSURE{0.30f, 0.55f};  // English, Welsh

static void test_a_growing_clip_counts_once() {
    LanguageAverage a;
    for (int i = 0; i < 6; ++i) a.add(clip(i, 2).data(), clip(i, 2).size(), ENGLISH);
    std::vector<float> once, grown;
    LanguageAverage b = a;
    auto whole = clip(9, 10);
    once = b.add(whole.data(), whole.size(), UNSURE);
    for (size_t s = 1; s <= 10; ++s) grown = a.add(whole.data(), 8000 + s * 16000, UNSURE);
    TEST_ASSERT_EQUAL_FLOAT(once[0], grown[0]);
    TEST_ASSERT_EQUAL_FLOAT(once[1], grown[1]);
    TEST_ASSERT_TRUE_MESSAGE(grown[0] > grown[1], "one unsure clip turned an English talk Welsh");
    // Its end, with earlier audio in front to make it long enough: still the same clip.
    auto padded = clip(8, 1);
    padded.resize(320 * 50);
    padded.insert(padded.end(), whole.begin(), whole.end());
    TEST_ASSERT_EQUAL_FLOAT(once[0], a.add(padded.data(), padded.size(), UNSURE)[0]);
}

static void test_the_next_clips_count() {
    LanguageAverage a;
    a.add(clip(1, 2).data(), clip(1, 2).size(), ENGLISH);
    std::vector<float> after;
    for (int i = 2; i < 5; ++i) after = a.add(clip(i, 2).data(), clip(i, 2).size(), UNSURE);  // each starts silent
    TEST_ASSERT_TRUE_MESSAGE(after[1] > after[0], "a talk that changed its language keeps the old one");
    a.clear();
    TEST_ASSERT_EQUAL_FLOAT(0.475f, a.add(clip(1, 2).data(), clip(1, 2).size(), ENGLISH)[0]);
}

RTY_TESTS(RUN_TEST(test_a_growing_clip_counts_once); RUN_TEST(test_the_next_clips_count);)
