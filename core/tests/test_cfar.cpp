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

// The cuts these tests were written for: short clips after a short pause, whatever the defaults are.
static CfarConfig short_clips() {
    CfarConfig c;
    c.post_ms = 500, c.max_ms = 5000;
    return c;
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
    CfarConfig c = short_clips();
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
    auto clips = run(short_clips(), step_up());
    std::printf("  background step -> %s\n", describe(clips).c_str());
    TEST_ASSERT_LESS_OR_EQUAL(1, clips.size());
    if (!clips.empty()) TEST_ASSERT_LESS_OR_EQUAL(800, clips[0].speech_ms);
}
static void test_os25_long_talk_continues() {
    auto clips = run(short_clips(), talk_12s());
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
    auto clips = run(short_clips(), two_talks(0.6));
    std::printf("  two talks -> %s\n", describe(clips).c_str());
    TEST_ASSERT_EQUAL(2, clips.size());
    TEST_ASSERT_TRUE(clips[1].overlapped);
}
static void test_min_clip_adds_earlier_audio() {  // 2 s of talk is a ~3.1 s clip; at least 5 s asked
    CfarConfig c = short_clips();
    c.min_clip_ms = 5000;
    auto talk = talk_2s();  // its noise is random: one signal for both runs
    auto plain = run(short_clips(), talk), longer = run(c, talk);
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
    CfarConfig c = short_clips();
    c.min_clip_ms = 8000;
    auto clips = run(c, two_talks(3));
    TEST_ASSERT_EQUAL(2, clips.size());
    TEST_ASSERT_TRUE(clips[1].overlapped);
}
static void test_os25_long_gap_apart() {  // 3 s apart: the old end left the 1 s backlog, no overlap
    auto clips = run(short_clips(), two_talks(3));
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
        CfarConfig c = short_clips();
        c.method = cs.method;
        c.os_rank_percent = cs.rank;
        holds_basics(c, cs.name);
        std::printf("  info %s: 2 s of talk -> %s; step -> %s; 12 s -> %s\n", cs.name,
                    describe(run(c, talk_2s())).c_str(), describe(run(c, step_up())).c_str(),
                    describe(run(c, talk_12s())).c_str());
    }
}

// The defaults (issue #16): a pause inside a sentence doesn't cut it, and talk goes on in one clip past 5 s.
static void test_defaults_keep_sentences_whole() {
    TEST_ASSERT_EQUAL(1, run(CfarConfig(), two_talks(0.8)).size());
    TEST_ASSERT_EQUAL(2, run(CfarConfig(), two_talks(3)).size());
    TEST_ASSERT_EQUAL(1, run(CfarConfig(), talk_12s()).size());
}
// The clip being made can be heard before it ends: the same audio as the finished clip's start.
static void test_growing_clip() {
    SpeechDetector d{CfarConfig()};
    auto talk = talk_2s();
    std::vector<Clip> out;
    Clip so_far;
    for (size_t i = 0; i < talk.s.size(); i += 800) {
        d.feed(talk.s.data() + i, std::min<size_t>(800, talk.s.size() - i), out);
        if (const Clip* g = d.growing()) {
            TEST_ASSERT_TRUE(out.empty());
            TEST_ASSERT_GREATER_OR_EQUAL(CfarConfig().min_speech_ms, g->speech_ms);
            TEST_ASSERT_GREATER_OR_EQUAL(so_far.samples.size(), g->samples.size());
            so_far = *g;
        }
    }
    TEST_ASSERT_EQUAL(1, out.size());
    TEST_ASSERT_GREATER_THAN(2 * 16000, so_far.samples.size());
    TEST_ASSERT_EQUAL(out[0].start_ms, so_far.start_ms);
    TEST_ASSERT_TRUE(std::equal(so_far.samples.begin(), so_far.samples.end(), out[0].samples.begin()));
    TEST_ASSERT_NULL(d.growing());
}

// One NaN or Inf sample, from a driver, doesn't leave the detector deaf, nor reaches the engine (#200).
static void test_bad_samples_are_silence() {
    for (float bad : {NAN, INFINITY, -INFINITY}) {
        SpeechDetector d{CfarConfig()};
        Signal twice = talk_2s();
        Signal again = talk_2s();
        twice.s.insert(twice.s.end(), again.s.begin(), again.s.end());
        twice.s[4 * 16000] = bad;  // in the first talk
        std::vector<Clip> out;
        for (size_t i = 0; i < twice.s.size(); i += 800)
            d.feed(twice.s.data() + i, std::min<size_t>(800, twice.s.size() - i), out);
        TEST_ASSERT_EQUAL(2, out.size());  // the second talk is heard too
        for (auto& clip : out)
            TEST_ASSERT_TRUE(
                std::all_of(clip.samples.begin(), clip.samples.end(), [](float s) { return std::isfinite(s); }));
        TEST_ASSERT_TRUE(std::isfinite(d.stats().threshold_db));
    }
}

// Without provisional text the clips are short, or text would come late; what the user set stays.
static void test_short_clips_without_updates() {
    auto shortened = [](CfarConfig c, const std::vector<float>& s, size_t from) {
        SpeechDetector d(c);
        std::vector<Clip> out;
        for (size_t i = 0; i < s.size(); i += 800) {
            d.shorten(i >= from);
            d.feed(s.data() + i, std::min<size_t>(800, s.size() - i), out);
        }
        return out;
    };
    const Signal signal = talk_12s();
    const auto& talk = signal.s;
    auto expected = run(short_clips(), signal);
    auto clips = shortened(CfarConfig(), talk, 0);
    TEST_ASSERT_EQUAL(expected.size(), clips.size());
    TEST_ASSERT_GREATER_THAN(2, clips.size());
    for (size_t i = 0; i < clips.size(); ++i) {
        TEST_ASSERT_EQUAL(expected[i].start_ms, clips[i].start_ms);
        TEST_ASSERT_EQUAL(expected[i].samples.size(), clips[i].samples.size());
    }
    auto late = shortened(CfarConfig(), talk, 9 * 16000);  // a clip of 8 s ends at once when the engine gets slow
    TEST_ASSERT_GREATER_THAN(6 * 16000, late[0].samples.size());
    TEST_ASSERT_LESS_THAN(10 * 16000, late[0].samples.size());
    TEST_ASSERT_TRUE(late[0].talk_continues);
    CfarConfig own;
    own.max_ms = 20000;
    TEST_ASSERT_EQUAL(1, shortened(own, talk, 0).size());
}
// When the engine keeps up: one slow run changes nothing, and it doesn't go back and forth.
static void test_pace() {
    Pace p;
    auto live_after = [&](std::initializer_list<double> runs) {
        for (double ms : runs) p.ran(ms);
        return p.live(1000);
    };
    TEST_ASSERT_TRUE(p.live(1000));
    TEST_ASSERT_FALSE(p.live(0));  // turned off
    TEST_ASSERT_TRUE(live_after({300, 3000, 300, 1200, 900}));
    TEST_ASSERT_FALSE(live_after({1200, 1001}));
    TEST_ASSERT_FALSE(live_after({900, 900, 900, 900}));  // not slow any more, but not clearly fast
    TEST_ASSERT_FALSE(live_after({500, 500, 600, 500, 500}));
    TEST_ASSERT_TRUE(live_after({160}));
    TEST_ASSERT_TRUE(p.gap_ms(1000) == 1000);
    TEST_ASSERT_TRUE(p.gap_ms(300) == 320);  // at most half of the engine's time
    Pace processor, card;
    processor.ran(4001);  // never fast: one is enough
    TEST_ASSERT_FALSE(processor.live(1000));
    card.ran(300), card.ran(4900);  // one odd clip on a fast PC
    TEST_ASSERT_TRUE(card.live(1000));
}

// A voice detector that hears a voice from 2 to 4 s, whatever the audio: loudness alone hears none in quiet noise.
struct FakeVoice : Detector {
    size_t cell = 320, heard = 0, answered = 0;
    void reset(int cell_ms) override { cell = (size_t)cell_ms * 16, heard = answered = 0; }
    void feed(const float*, size_t count, std::vector<float>& speech) override {
        for (heard += count; (answered + 1) * cell <= heard; ++answered) {
            size_t ms = answered * cell / 16;
            speech.push_back(ms >= 2000 && ms < 4000 ? 0.9f : 0.1f);
        }
    }
};

static std::vector<Clip> run_with_voice(SpeechDetector& d) {
    Signal sig;
    sig.add_noise(6, -60);
    std::vector<Clip> out;
    for (size_t i = 0; i < sig.s.size(); i += 800)
        d.feed(sig.s.data() + i, std::min<size_t>(800, sig.s.size() - i), out);
    return out;
}

// The voice detector decides (#173): its speech makes the clip; loudness is only counted.
static void test_voice_decides() {
    CfarConfig c;
    FakeVoice voice;
    SpeechDetector d(c, &voice, true);
    auto clips = run_with_voice(d);
    TEST_ASSERT_EQUAL(1, clips.size());
    TEST_ASSERT_INT_WITHIN(100, 4000, (int)clips[0].speech_end_ms);
    TEST_ASSERT_EQUAL(100, d.voice().yes);          // 2 s of 20 ms cells
    TEST_ASSERT_EQUAL(0, d.loud().yes);             // quiet noise: no speech by loudness
    TEST_ASSERT_GREATER_THAN(250, d.loud().cells);  // but it heard the audio, for the log
}

// Loudness decides: the voice detector's speech is only counted, no clip.
static void test_loudness_decides() {
    CfarConfig c;
    FakeVoice voice;
    SpeechDetector d(c, &voice, false);
    TEST_ASSERT_EQUAL(0, run_with_voice(d).size());
    TEST_ASSERT_EQUAL(100, d.voice().yes);
    d.voice().clear();
    TEST_ASSERT_EQUAL(0, d.voice().cells);
}

RTY_TESTS(RUN_TEST(test_alpha_ca); RUN_TEST(test_alpha_os_gives_pfa); RUN_TEST(test_alpha_so_ca_go_order);
          RUN_TEST(test_os25_talk_one_clip); RUN_TEST(test_defaults_keep_sentences_whole); RUN_TEST(test_growing_clip);
          RUN_TEST(test_bad_samples_are_silence); RUN_TEST(test_short_clips_without_updates); RUN_TEST(test_pace);
          RUN_TEST(test_os25_step_short); RUN_TEST(test_os25_long_talk_continues);
          RUN_TEST(test_os25_short_gap_overlaps); RUN_TEST(test_os25_long_gap_apart);
          RUN_TEST(test_min_clip_adds_earlier_audio); RUN_TEST(test_min_clip_overlaps_previous);
          RUN_TEST(test_other_methods); RUN_TEST(test_voice_decides); RUN_TEST(test_loudness_decides);)
