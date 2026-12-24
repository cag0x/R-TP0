// Unit test for the chain: detectors combined (speech when any says so), and a denoiser's delay taken out.
#include "rty/core/clips.h"
#include <cmath>
#include <functional>
#include <vector>
#include "rty_test.h"

using namespace rty::audio;

// Says speech for the cells `speech` picks, `lag` cells late (a look-ahead).
struct Scripted : Detector {
    std::function<bool(long long cell)> speech;
    int lag = 0;
    size_t cell_samples = 0, heard = 0;
    long long sent = 0;
    void reset(int cell_ms) override { cell_samples = (size_t)16 * (size_t)cell_ms, heard = 0, sent = 0; }
    void feed(const float*, size_t count, std::vector<float>& out) override {
        heard += count;
        for (; sent + lag < (long long)(heard / cell_samples); ++sent) out.push_back(speech(sent) ? 0.9f : 0.1f);
    }
};

// Speech where a cell's mean level is over 0.1.
struct Level : Detector {
    size_t cell_samples = 0;
    std::vector<float> cell;
    void reset(int cell_ms) override { cell_samples = (size_t)16 * (size_t)cell_ms, cell.clear(); }
    void feed(const float* s, size_t count, std::vector<float>& out) override {
        for (size_t i = 0; i < count; ++i) {
            cell.push_back(std::fabs(s[i]));
            if (cell.size() < cell_samples) continue;
            double sum = 0;
            for (float v : cell) sum += v;
            out.push_back(sum / (double)cell.size() > 0.1 ? 1.0f : 0.0f);
            cell.clear();
        }
    }
};

// Halves the audio, `delay` samples late.
struct Halver : Denoiser {
    size_t delay = 480;
    std::vector<float> line;
    void reset() override { line.assign(delay, 0.0f); }
    size_t delay_samples() const override { return delay; }
    void process(const float* s, size_t count, std::vector<float>& out) override {
        for (size_t i = 0; i < count; ++i) {
            line.push_back(s[i] * 0.5f);
            out.push_back(line.front());
            line.erase(line.begin());
        }
    }
};

static ClipConfig rules() {
    ClipConfig c;
    c.backlog_ms = 0, c.post_ms = 100, c.overlap_ms = 0, c.min_speech_ms = 0;
    return c;
}

static std::vector<Clip> run(Chain& chain, const std::vector<float>& audio) {
    std::vector<Clip> out;
    for (size_t i = 0; i < audio.size(); i += 700)  // blocks that don't line up with cells
        chain.feed(audio.data() + i, std::min<size_t>(700, audio.size() - i), out);
    return out;
}

static void test_any_detector_says_speech() {
    Scripted a, b;
    a.speech = [](long long k) { return k >= 50 && k < 100; };   // 1.0-2.0 s
    b.speech = [](long long k) { return k >= 200 && k < 250; };  // 4.0-5.0 s
    b.lag = 7;
    Chain chain(rules(), {&a, &b});
    auto clips = run(chain, std::vector<float>(16000 * 7, 0.0f));
    TEST_ASSERT_EQUAL(2, (int)clips.size());
    TEST_ASSERT_EQUAL(1000, (int)clips[0].start_ms);
    TEST_ASSERT_EQUAL(1000, clips[0].speech_ms);
    TEST_ASSERT_EQUAL(4000, (int)clips[1].start_ms);
    TEST_ASSERT_EQUAL(5000, (int)clips[1].speech_end_ms);
}

// "After speech" at 0 ms (#224): the first quiet cell ends the clip; before, every speech cell did, and none was sent.
static void test_no_wait_after_speech() {
    Scripted a;
    a.speech = [](long long k) { return k >= 50 && k < 60; };  // 10 cells, 1.0-1.2 s
    ClipConfig c = rules();
    c.post_ms = 0, c.min_speech_ms = 100;
    Chain chain(c, {&a});
    auto clips = run(chain, std::vector<float>(16000 * 2, 0.0f));
    TEST_ASSERT_EQUAL(1, (int)clips.size());
    TEST_ASSERT_EQUAL(200, clips[0].speech_ms);
    TEST_ASSERT_EQUAL(1200, (int)clips[0].speech_end_ms);
}

// A cough dropped as too little speech doesn't take the next clip's "Before speech" away (#225): its audio is the
// backlog, so the talk at 1.7 s starts 1 s early, and doesn't count as repeating a clip.
static void test_backlog_after_a_dropped_sound() {
    Scripted a;
    a.speech = [](long long k) { return (k >= 50 && k < 55) || (k >= 85 && k < 125); };  // a cough, then talk
    ClipConfig c;  // the defaults: 1 s before speech, 300 ms of speech at least
    c.post_ms = 500;
    Chain chain(c, {&a});
    auto clips = run(chain, std::vector<float>(16000 * 4, 0.0f));
    TEST_ASSERT_EQUAL(1, (int)clips.size());
    TEST_ASSERT_EQUAL(700, (int)clips[0].start_ms);
    TEST_ASSERT_FALSE(clips[0].overlapped);
}

// A tone from 1 to 2 s: wherever the denoiser puts it, the clip starts at 1 s.
static void check_denoised(bool denoise_clips, float want) {
    std::vector<float> audio(16000 * 4, 0.0f);
    for (size_t i = 16000; i < 32000; ++i) audio[i] = 0.8f;
    Level level;
    Halver halver;
    Chain chain(rules(), {&level}, &halver, denoise_clips);
    auto clips = run(chain, audio);
    TEST_ASSERT_EQUAL(1, (int)clips.size());
    TEST_ASSERT_EQUAL(1000, (int)clips[0].start_ms);
    TEST_ASSERT_EQUAL(1000, clips[0].speech_ms);
    TEST_ASSERT_EQUAL_FLOAT(want, clips[0].samples[0]);  // the clip's audio: original or cleaned, lined up
    TEST_ASSERT_EQUAL_FLOAT(want, clips[0].samples[15999]);
}
static void test_denoiser_delay_taken_out() { check_denoised(false, 0.8f); }
// A denoiser plugin's NaN is silence to the detectors and in the clip (#200).
static void test_denoiser_nan_is_silence() {
    struct Spoiler : Halver {
        void process(const float* s, size_t count, std::vector<float>& out) override {
            Halver::process(s, count, out);
            if (!out.empty()) out[0] = NAN;
        }
    } spoiler;
    std::vector<float> audio(16000 * 4, 0.0f);
    for (size_t i = 16000; i < 32000; ++i) audio[i] = 0.8f;
    Level level;
    Chain chain(rules(), {&level}, &spoiler, true);
    auto clips = run(chain, audio);
    TEST_ASSERT_EQUAL(1, (int)clips.size());
    for (float s : clips[0].samples) TEST_ASSERT_TRUE(std::isfinite(s));
}
static void test_denoised_clips() { check_denoised(true, 0.4f); }

// Talk that ends just after a cut at max_ms: its last words still go to the engine (issue #220).
static void test_end_after_a_cut_is_sent() {
    Scripted talk;
    talk.speech = [](long long k) { return k < 260; };  // 5.2 s of talk, then quiet
    ClipConfig c;
    c.max_ms = 5000;
    Chain chain(c, {&talk});
    auto clips = run(chain, std::vector<float>(16000 * 7, 0.0f));
    TEST_ASSERT_EQUAL(2, (int)clips.size());
    TEST_ASSERT_TRUE(clips[0].talk_continues);
    TEST_ASSERT_EQUAL(5200, (int)clips[1].speech_end_ms);
    c.min_speech_ms = 1000, c.max_ms = 500;  // the settings allow it: clips are sent all the same
    Chain odd(c, {&talk});
    TEST_ASSERT_TRUE(run(odd, std::vector<float>(16000 * 7, 0.0f)).size() >= 10);
}

// The longest clip the settings allow, with the most sound before speech: still no clip over whisper's 30 s (#247).
static void test_no_clip_over_30_s() {
    Scripted talk;
    talk.speech = [](long long k) { return k >= 300 && k < 3600; };  // a minute of talk after 6 s of quiet
    ClipConfig c;
    c.max_ms = 30000, c.backlog_ms = 5000;
    Chain chain(c, {&talk});
    auto clips = run(chain, std::vector<float>(16000 * 80, 0.0f));
    TEST_ASSERT_TRUE(clips.size() >= 3);
    for (auto& clip : clips) TEST_ASSERT_TRUE(clip.samples.size() <= (size_t)16000 * 30);
}

RTY_TESTS(RUN_TEST(test_any_detector_says_speech); RUN_TEST(test_end_after_a_cut_is_sent);
          RUN_TEST(test_no_wait_after_speech); RUN_TEST(test_backlog_after_a_dropped_sound);
          RUN_TEST(test_no_clip_over_30_s); RUN_TEST(test_denoiser_delay_taken_out); RUN_TEST(test_denoised_clips);
          RUN_TEST(test_denoiser_nan_is_silence);)
