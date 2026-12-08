// Unit test for the CFAR speech detector, on generated audio: noise, syllable-like tone bursts, clicks, steps.
#include "core/cfar.h"
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>

using namespace rty::audio;
static int g_fail = 0;
static void check(const std::string& name, bool ok) {
    std::printf("%s: %s\n", ok ? "pass" : "FAIL", name.c_str());
    if (!ok) g_fail = 1;
}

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
            if (voiced) v += amp(dbfs) * 1.414f * (float)std::sin(2 * 3.14159265 * 1000 * i / 16000.0);
            s.push_back(v);
        }
    }
};

static std::vector<Clip> run(const CfarConfig& c, const Signal& sig) {
    SpeechDetector d(c);
    std::vector<Clip> out;
    for (size_t i = 0; i < sig.s.size(); i += 800) d.feed(sig.s.data() + i, std::min<size_t>(800, sig.s.size() - i), out);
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

int main() {
    // alpha
    double ca = cfar_alpha(CfarConfig::Method::CA, 32, 0, 1e-3);
    check("CA alpha for N=32, Pfa=1e-3 is ~7.71", std::fabs(ca - 7.71) < 0.01);
    double os = cfar_alpha(CfarConfig::Method::OS, 50, 13, 1e-3);
    double p = 1;
    for (int i = 0; i < 13; ++i) p *= (50.0 - i) / (50.0 - i + os);
    check("OS alpha gives back Pfa", std::fabs(p - 1e-3) < 1e-9);

    // GO / SO: alpha gives back Pfa through the published formulas; SO needs more margin than CA, GO less.
    double so = cfar_alpha(CfarConfig::Method::SO, 50, 0, 1e-3), go = cfar_alpha(CfarConfig::Method::GO, 50, 0, 1e-3);
    double ca50 = cfar_alpha(CfarConfig::Method::CA, 50, 0, 1e-3);
    std::printf("  alpha N=50 Pfa=1e-3: CA %.2f GO %.2f SO %.2f OS(k=13) %.2f\n", ca50, go, so, os);
    check("SO alpha > CA alpha > GO alpha", so > ca50 && ca50 > go);
    check("one side of SO is CA's formula at T=0: Pfa 1", std::fabs(cfar_alpha(CfarConfig::Method::SO, 2, 0, 0.999999)) < 0.01);

    struct Case { CfarConfig::Method method; int rank; const char* name; };
    for (Case cs : {Case{CfarConfig::Method::CA, 75, "CA"}, Case{CfarConfig::Method::GO, 75, "GO"},
                    Case{CfarConfig::Method::SO, 75, "SO"}, Case{CfarConfig::Method::OS, 75, "OS 75%"},
                    Case{CfarConfig::Method::OS, 25, "OS 25%"}}) {
        CfarConfig c;
        c.method = cs.method;
        c.os_rank_percent = cs.rank;
        std::string m = std::string(cs.name) + ": ";
        // Only the default (OS 25%) is held to the speech cases: on real VRChat audio the others barely trigger
        // (extended-target masking), so they're reported, not asserted.
        bool is_default = cs.method == CfarConfig().method && cs.rank == CfarConfig().os_rank_percent;
        auto expect = [&](const std::string& name, bool ok) {
            if (is_default || ok) check(name, ok);
            else std::printf("info: %s does not hold (expected for %s)\n", name.c_str(), cs.name);
        };

        Signal talk;  // 3 s noise, 2 s talk, 3 s noise
        talk.add_noise(3, -40);
        talk.add_talk(2, -15, -40);
        talk.add_noise(3, -40);
        auto clips = run(c, talk);
        std::printf("  %s2 s of talk -> %s\n", m.c_str(), describe(clips).c_str());
        expect(m + "one clip for 2 s of talk", clips.size() == 1);
        if (clips.size() == 1) {
            double s = clips[0].samples.size() / 16000.0;
            expect(m + "clip holds backlog + talk + post (2.6..3.6 s)", s > 2.6 && s < 3.6);
            // Times are in the stream: the talk runs from 3 to 5 s (its last syllable may end a little early).
            check(m + "the clip's speech ends at the talk's end (4.7..5.1 s)",
                  clips[0].speech_end_ms > 4700 && clips[0].speech_end_ms <= 5100);
            check(m + "the clip starts with backlog_ms before the talk",
                  std::llabs(clips[0].start_ms - (3000 - c.backlog_ms)) <= 200);
        }

        Signal click;
        click.add_noise(3, -40);
        click.add_talk(0.04, -10, -40, 40, 0);
        click.add_noise(3, -40);
        clips = run(c, click);
        check(m + "a 40 ms click makes no clip", clips.empty());

        Signal step;  // the background gets 20 dB louder and stays
        step.add_noise(3, -40);
        step.add_noise(5, -20);
        clips = run(c, step);
        std::printf("  %sbackground step -> %s\n", m.c_str(), describe(clips).c_str());
        // OS-CFAR's known edge effect: at a lasting step up, the lagging window is still quiet for a moment. With at
        // most lookahead_ms of the window ahead (user: 200 ms), it takes ~0.6 s of the new level behind the CUT.
        expect(m + "a lasting background step makes at most one short clip",
               clips.size() <= 1 && (clips.empty() || clips[0].speech_ms <= 800));

        Signal quiet;
        quiet.add_noise(6, -70);  // below min_level_db
        quiet.add_talk(1, -62, -70);
        check(m + "nothing below the minimum level", run(c, quiet).empty());

        Signal long_talk;
        long_talk.add_noise(3, -40);
        long_talk.add_talk(12, -15, -40);
        long_talk.add_noise(3, -40);
        clips = run(c, long_talk);
        std::printf("  %s12 s of talk -> %s\n", m.c_str(), describe(clips).c_str());
        expect(m + "12 s of talk cut at max_ms into continued clips",
              clips.size() >= 3 && clips[0].talk_continues && !clips.back().talk_continues);
        if (is_default && clips.size() >= 2) {
            // The second clip starts with the first one's last 500 ms.
            auto& a = clips[0].samples;
            auto& b = clips[1].samples;
            bool same = b.size() >= 8000 && std::equal(a.end() - 8000, a.end(), b.begin());
            check(m + "a continued clip starts with the previous clip's last overlap_ms", same && clips[1].overlapped);
            check(m + "the first clip doesn't overlap anything", !clips[0].overlapped);
        }

        Signal two;  // two talks 300 ms apart (post 200): separate clips, the second overlapping the first
        two.add_noise(3, -40);
        two.add_talk(1.2, -15, -40);
        two.add_noise(0.6, -40);
        two.add_talk(1.2, -15, -40);
        two.add_noise(3, -40);
        clips = run(c, two);
        std::printf("  %stwo talks -> %s\n", m.c_str(), describe(clips).c_str());
        if (is_default) check(m + "talk after a short gap overlaps the last clip", clips.size() == 2 && clips[1].overlapped);

        Signal apart;  // two talks 3 s apart: no overlap (the old end left the 1 s backlog)
        apart.add_noise(3, -40);
        apart.add_talk(1.2, -15, -40);
        apart.add_noise(3, -40);
        apart.add_talk(1.2, -15, -40);
        apart.add_noise(3, -40);
        clips = run(c, apart);
        if (is_default) check(m + "talk after a long gap doesn't overlap", clips.size() == 2 && !clips[1].overlapped);
    }
    return g_fail;
}
