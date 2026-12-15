// Unit test for the CFAR speech detector, on generated audio: noise, syllable-like tone bursts, clicks, steps.
#define _USE_MATH_DEFINES  // M_PI, for MSVC too
#include "rty/core/cfar.h"
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include "rty_test.h"

using namespace rty::audio;

static uint32_t g_seed = 12345;
static float noise() {  // uniform -1..1, deterministic
    g_seed = g_seed * 1664525 + 1013904223;
    return (g_seed >> 8) / 8388608.0f - 1;
}
static float amp(double dbfs) { return (float)std::pow(10.0, dbfs / 20); }

struct Signal {
    std::vector<float> s;
    void add_noise(double seconds, double dbfs) {  // uniform noise: rms = amp/sqrt(3)
        for (size_t i = 0, n = (size_t)(seconds * 16000); i < n; ++i) s.push_back(amp(dbfs) * 1.732f * noise());
    }
    // Syllables: a 1 kHz tone `on` ms, then `off` ms of the background only, for `seconds`.
    void add_talk(double seconds, double dbfs, double noise_dbfs, int on = 150, int off = 100) {
        for (size_t i = 0, n = (size_t)(seconds * 16000); i < n; ++i) {
            bool voiced = (i * 1000 / 16000) % (on + off) < (size_t)on;
            float v = amp(noise_dbfs) * 1.732f * noise();
            if (voiced) v += amp(dbfs) * 1.414f * (float)std::sin(2 * M_PI * 1000 * i / 16000.0);
            s.push_back(v);
        }
    }
};

static std::vector<Clip> run(const CfarConfig& c, const Signal& sig) {
    SpeechDetector d(c);
    std::vector<Clip> out;
    for (size_t i = 0; i < sig.s.size(); i += 800)
        d.feed(sig.s.data() + i, std::min<size_t>(800, sig.s.size() - i), out);
    return out;
}

static std::string describe(const std::vector<Clip>& clips) {
    std::string out = std::to_string(clips.size()) + " clips:";
    char buf[64];
    for (auto& c : clips) {
        std::snprintf(buf, sizeof buf, " [%.2f s, speech %d ms%s]", c.samples.size() / 16000.0, c.speech_ms,
                      c.talk_continues ? ", continues" : "");
        out += buf;
    }
    return out;
}

static void test_alpha_ca() { TEST_ASSERT_DOUBLE_WITHIN(0.01, 7.71, cfar_alpha(CfarConfig::Method::CA, 32, 0, 1e-3)); }
static void test_alpha_os_gives_pfa() {
    double os = cfar_alpha(CfarConfig::Method::OS, 50, 13, 1e-3), p = 1;
    for (int i = 0; i < 13; ++i) p *= (50.0 - i) / (50.0 - i + os);
    TEST_ASSERT_DOUBLE_WITHIN(1e-9, 1e-3, p);
}
// GO / SO: SO needs more margin than CA, GO less; one side of SO at T=0 is CA's formula, Pfa 1.
static void test_alpha_so_ca_go_order() {
    double so = cfar_alpha(CfarConfig::Method::SO, 50, 0, 1e-3), go = cfar_alpha(CfarConfig::Method::GO, 50, 0, 1e-3);
    double ca = cfar_alpha(CfarConfig::Method::CA, 50, 0, 1e-3);
    std::printf("  alpha N=50 Pfa=1e-3: CA %.2f GO %.2f SO %.2f\n", ca, go, so);
    TEST_ASSERT_GREATER_THAN_DOUBLE(ca, so);
    TEST_ASSERT_GREATER_THAN_DOUBLE(go, ca);
    TEST_ASSERT_DOUBLE_WITHIN(0.01, 0, cfar_alpha(CfarConfig::Method::SO, 2, 0, 0.999999));
}

// The signals, all with a -40 dBFS background.
static Signal talk_2s() {  // 3 s noise, 2 s talk, 3 s noise
    Signal s;
    s.add_noise(3, -40);
    s.add_talk(2, -15, -40);
    s.add_noise(3, -40);
    return s;
}
static Signal click_40ms() {
    Signal s;
    s.add_noise(3, -40);
    s.add_talk(0.04, -10, -40, 40, 0);
    s.add_noise(3, -40);
    return s;
}
static Signal step_up() {  // the background gets 20 dB louder and stays
    Signal s;
    s.add_noise(3, -40);
    s.add_noise(5, -20);
    return s;
}
static Signal below_minimum() {
    Signal s;
    s.add_noise(6, -70);  // below min_level_db
    s.add_talk(1, -62, -70);
    return s;
}
static Signal talk_12s() {
    Signal s;
    s.add_noise(3, -40);
    s.add_talk(12, -15, -40);
    s.add_noise(3, -40);
    return s;
}
static Signal two_talks(double gap) {
    Signal s;
    s.add_noise(3, -40);
    s.add_talk(1.2, -15, -40);
    s.add_noise(gap, -40);
    s.add_talk(1.2, -15, -40);
    s.add_noise(3, -40);
    return s;
}

// What every method must do: no clip from a click or from audio below the minimum, and clip times in the stream.
static void holds_basics(const CfarConfig& c, const char* name) {
    TEST_ASSERT_TRUE_MESSAGE(run(c, click_40ms()).empty(), name);
    TEST_ASSERT_TRUE_MESSAGE(run(c, below_minimum()).empty(), name);
    auto clips = run(c, talk_2s());
    if (clips.size() == 1) {  // the talk runs from 3 to 5 s (its last syllable may end a little early)
        TEST_ASSERT_INT_WITHIN_MESSAGE(200, 4900, (int)clips[0].speech_end_ms, name);
        TEST_ASSERT_INT_WITHIN_MESSAGE(200, 3000 - c.backlog_ms, (int)clips[0].start_ms, name);
    }
}

// The default, OS 25%: the only one that held on syllable-like and real VRChat audio, so held to every case.
static void test_os25_talk_one_clip() {
    CfarConfig c;
    auto clips = run(c, talk_2s());
    std::printf("  2 s of talk -> %s\n", describe(clips).c_str());
    TEST_ASSERT_EQUAL(1, clips.size());
    double s = clips[0].samples.size() / 16000.0;  // backlog + talk + post
    TEST_ASSERT_DOUBLE_WITHIN(0.5, 3.1, s);
    holds_basics(c, "OS 25%");
}
static void test_os25_step_short() {
    // OS-CFAR's known edge effect: at a lasting step up, the window behind the CUT is still quiet for a moment.
    // With at most lookahead_ms of the window ahead (user: 200 ms), it takes ~0.6 s of the new level behind it.
    auto clips = run(CfarConfig(), step_up());
    std::printf("  background step -> %s\n", describe(clips).c_str());
    TEST_ASSERT_LESS_OR_EQUAL(1, clips.size());
    if (!clips.empty()) TEST_ASSERT_LESS_OR_EQUAL(800, clips[0].speech_ms);
}
static void test_os25_long_talk_continues() {
    auto clips = run(CfarConfig(), talk_12s());
    std::printf("  12 s of talk -> %s\n", describe(clips).c_str());
    TEST_ASSERT_GREATER_OR_EQUAL(3, clips.size());  // cut at max_ms
    TEST_ASSERT_TRUE(clips[0].talk_continues);
    TEST_ASSERT_FALSE(clips.back().talk_continues);
    TEST_ASSERT_FALSE(clips[0].overlapped);
    // The second clip starts with the first one's last overlap_ms (500 ms).
    auto& a = clips[0].samples;
    auto& b = clips[1].samples;
    TEST_ASSERT_GREATER_OR_EQUAL(8000, b.size());
    TEST_ASSERT_TRUE(std::equal(a.end() - 8000, a.end(), b.begin()));
    TEST_ASSERT_TRUE(clips[1].overlapped);
}
static void test_os25_short_gap_overlaps() {  // 600 ms apart: separate clips, the second starting with the first's end
    auto clips = run(CfarConfig(), two_talks(0.6));
    std::printf("  two talks -> %s\n", describe(clips).c_str());
    TEST_ASSERT_EQUAL(2, clips.size());
    TEST_ASSERT_TRUE(clips[1].overlapped);
}
static void test_min_clip_adds_earlier_audio() {  // 2 s of talk is a ~3.1 s clip; at least 5 s asked
    CfarConfig c;
    c.min_clip_ms = 5000;
    auto talk = talk_2s();  // its noise is random: one signal for both runs
    auto plain = run(CfarConfig(), talk), longer = run(c, talk);
    TEST_ASSERT_EQUAL(1, plain.size());
    TEST_ASSERT_EQUAL(1, longer.size());
    TEST_ASSERT_EQUAL(5 * 16000, longer[0].samples.size());
    auto& a = plain[0].samples;
    auto& b = longer[0].samples;
    TEST_ASSERT_TRUE(std::equal(a.begin(), a.end(), b.end() - a.size()));  // the same clip, earlier audio in front
    TEST_ASSERT_EQUAL(plain[0].start_ms - (long long)(b.size() - a.size()) / 16, longer[0].start_ms);
    TEST_ASSERT_FALSE(longer[0].overlapped);  // nothing was sent before it
}
static void test_min_clip_overlaps_previous() {  // two talks 3 s apart: lengthened, the second reaches into the first
    CfarConfig c;
    c.min_clip_ms = 8000;
    auto clips = run(c, two_talks(3));
    TEST_ASSERT_EQUAL(2, clips.size());
    TEST_ASSERT_TRUE(clips[1].overlapped);
}
static void test_os25_long_gap_apart() {  // 3 s apart: the old end left the 1 s backlog, no overlap
    auto clips = run(CfarConfig(), two_talks(3));
    TEST_ASSERT_EQUAL(2, clips.size());
    TEST_ASSERT_FALSE(clips[1].overlapped);
}

// CA, GO, SO and OS 75% barely trigger on real audio (extended-target masking): held to the basics, the rest reported.
static void test_other_methods() {
    struct Case {
        CfarConfig::Method method;
        int rank;
        const char* name;
    };
    for (Case cs : {Case{CfarConfig::Method::CA, 75, "CA"}, Case{CfarConfig::Method::GO, 75, "GO"},
                    Case{CfarConfig::Method::SO, 75, "SO"}, Case{CfarConfig::Method::OS, 75, "OS 75%"}}) {
        CfarConfig c;
        c.method = cs.method;
        c.os_rank_percent = cs.rank;
        holds_basics(c, cs.name);
        std::printf("  info %s: 2 s of talk -> %s; step -> %s; 12 s -> %s\n", cs.name,
                    describe(run(c, talk_2s())).c_str(), describe(run(c, step_up())).c_str(),
                    describe(run(c, talk_12s())).c_str());
    }
}

RTY_TESTS(RUN_TEST(test_alpha_ca); RUN_TEST(test_alpha_os_gives_pfa); RUN_TEST(test_alpha_so_ca_go_order);
          RUN_TEST(test_os25_talk_one_clip); RUN_TEST(test_os25_step_short); RUN_TEST(test_os25_long_talk_continues);
          RUN_TEST(test_os25_short_gap_overlaps); RUN_TEST(test_os25_long_gap_apart);
          RUN_TEST(test_min_clip_adds_earlier_audio); RUN_TEST(test_min_clip_overlaps_previous);
          RUN_TEST(test_other_methods);)
