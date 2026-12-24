// Unit test for the live pipeline with an engine that is busy for as long as the test wants: stopping never waits for
// it, a stopped run's results are told apart, and the engine gets one clip at a time. No sound and no audio device.
#include "rty/app/pipeline.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <vector>
#include "rty_test.h"
#include "talk.h"

using rty::app::Pipeline;
using Clock = std::chrono::steady_clock;

static const UINT WM_RESULT = WM_APP + 1;
static HWND g_wnd;

// Stays in process() until released.
struct BusyEngine : rty::models::Engine {
    std::atomic<int> started{0}, inside{0}, most_inside{0};
    std::atomic<bool> released{false};
    bool load(const std::wstring&) override { return true; }
    void process(const float*, size_t, std::vector<rty::models::Result>& out) override {
        int n = ++inside;
        if (n > most_inside) most_inside = n;
        ++started;
        while (!released) Sleep(1);
        rty::models::Result r;
        r.text = "clip";
        out.push_back(r);
        --inside;
    }
};

template <class F>
static bool becomes(F done) {
    for (auto end = Clock::now() + std::chrono::seconds(10); Clock::now() < end; Sleep(1))
        if (done()) return true;
    return false;
}

static int ms_since(Clock::time_point t) {
    return (int)std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t).count();
}

// Listens to a device that doesn't exist: the audio comes from hear_for_test() only.
static void start(Pipeline& p, rty::models::Engine& engine, int update_ms = 0) {
    rty::audio::Device none;
    none.name = "no such device";
    std::string why;
    rty::audio::CfarConfig config;
    config.update_ms = update_ms;
    TEST_ASSERT_TRUE(p.start(&engine, &none, config, why));
}

static void hear(Pipeline& p) {
    auto s = talk();
    p.hear_for_test(s.data(), s.size());
}

// The texts posted so far that the app would show.
static std::string shown(Pipeline& p) {
    std::string out;
    MSG msg;
    while (PeekMessageW(&msg, g_wnd, WM_RESULT, WM_RESULT, PM_REMOVE)) {
        std::unique_ptr<rty::models::Result> r((rty::models::Result*)msg.lParam);
        if (p.is_current(msg.wParam) && (r->flags & rty::models::RESULT_FINAL)) out += r->text + ";";
    }
    return out;
}

static void test_stop_does_not_wait_for_the_engine() {
    BusyEngine engine;
    Pipeline p(g_wnd, WM_RESULT, rty::logging::Logger("test"), L".");
    start(p, engine);
    hear(p);
    TEST_ASSERT_TRUE_MESSAGE(becomes([&] { return engine.started == 1; }), "the clip didn't reach the engine");
    auto t = Clock::now();
    p.stop();
    int took = ms_since(t);
    TEST_ASSERT_LESS_THAN_MESSAGE(1000, took, "stop() waited for the engine");
    TEST_ASSERT_FALSE(p.running());
    TEST_ASSERT_FALSE_MESSAGE(p.wait_idle(0), "the engine is still busy");
    engine.released = true;
    TEST_ASSERT_TRUE(p.wait_idle(10000));
    TEST_ASSERT_EQUAL_STRING("", shown(p).c_str());
    TEST_ASSERT_EQUAL_STRING("", p.take_heard().c_str());
}

// A result posted just before the stop is still in the window's queue: it isn't shown either.
static void test_posted_result_is_dropped() {
    BusyEngine engine;
    engine.released = true;
    Pipeline p(g_wnd, WM_RESULT, rty::logging::Logger("test"), L".");
    start(p, engine);
    hear(p);
    TEST_ASSERT_TRUE(becomes([&] { return engine.started == 1; }) && p.wait_idle(10000));
    p.stop();
    TEST_ASSERT_EQUAL_STRING("", shown(p).c_str());
}

// A result's times are its clip's, in the audio stream: not the engine's own, which count from the clip's start.
static void test_result_times() {
    struct Timed : rty::models::Engine {
        std::atomic<int> samples{0};
        bool load(const std::wstring&) override { return true; }
        void process(const float*, size_t count, std::vector<rty::models::Result>& out) override {
            samples = (int)count;
            rty::models::Result r;
            r.text = "clip";
            r.end_ms = 300;
            out.push_back(r);
        }
    } engine;
    Pipeline p(g_wnd, WM_RESULT, rty::logging::Logger("test"), L".");
    start(p, engine);
    for (long long after : {0, 4000}) {  // talk() is 4 s long
        engine.samples = 0;
        hear(p);
        TEST_ASSERT_TRUE(becomes([&] { return engine.samples > 0; }) && p.wait_idle(10000));
        std::unique_ptr<rty::models::Result> r;
        TEST_ASSERT_TRUE(becomes([&] {  // other messages say that the device is gone
            MSG msg;
            if (PeekMessageW(&msg, g_wnd, WM_RESULT, WM_RESULT, PM_REMOVE)) r.reset((rty::models::Result*)msg.lParam);
            return r && (r->flags & rty::models::RESULT_FINAL);
        }));
        TEST_ASSERT_TRUE(r->start_ms >= after && r->start_ms <= after + 1000);
        TEST_ASSERT_EQUAL(engine.samples / 16, r->end_ms - r->start_ms);
    }
}

static void test_start_again_while_busy() {
    BusyEngine engine;
    Pipeline p(g_wnd, WM_RESULT, rty::logging::Logger("test"), L".");
    start(p, engine);
    hear(p);
    TEST_ASSERT_TRUE(becomes([&] { return engine.started == 1; }));
    auto t = Clock::now();
    for (int i = 0; i < 3; ++i) p.stop(), start(p, engine);
    int took = ms_since(t);
    TEST_ASSERT_LESS_THAN_MESSAGE(5000, took, "starting again waited for the engine");
    hear(p);
    engine.released = true;
    TEST_ASSERT_TRUE_MESSAGE(becomes([&] { return engine.started == 2; }) && p.wait_idle(10000), "no second clip");
    TEST_ASSERT_EQUAL_STRING_MESSAGE("clip;", shown(p).c_str(), "only the new run's clip");
    TEST_ASSERT_EQUAL_MESSAGE(1, engine.most_inside, "one clip at a time");
}

// Says how much it heard, after a while.
struct CountingEngine : rty::models::Engine {
    std::atomic<int> runs{0};
    int takes_ms = 0;
    bool silent_end = false;  // finds nothing in a whole clip (over 2.5 s), as if it was no speech after all
    bool load(const std::wstring&) override { return true; }
    void process(const float*, size_t count, std::vector<rty::models::Result>& out) override {
        Sleep(takes_ms);
        rty::models::Result r;
        r.text = std::to_string(count);
        if (!silent_end || count < 40000) out.push_back(r);
        ++runs;
    }
};

// Every result posted for a talk heard in 50 ms blocks, each block once the engine is done with the one before. Without
// pauses: every 500 ms the pipeline looks for the missing device and starts the detector over.
static std::vector<rty::models::Result> hear_slowly(Pipeline& p) {
    auto s = talk();
    for (size_t i = 0; i < s.size(); i += 800) {
        p.hear_for_test(s.data() + i, std::min<size_t>(800, s.size() - i));
        for (auto t = Clock::now(); Clock::now() - t < std::chrono::milliseconds(2);) {}  // Sleep() can take 15 ms
        TEST_ASSERT_TRUE(p.wait_idle(10000));
    }
    std::vector<rty::models::Result> out;
    TEST_ASSERT_TRUE(becomes([&] {
        MSG msg;
        while (PeekMessageW(&msg, g_wnd, WM_RESULT, WM_RESULT, PM_REMOVE)) {
            std::unique_ptr<rty::models::Result> r((rty::models::Result*)msg.lParam);
            if (p.is_current(msg.wParam) && r->text.find("Waiting") != 0 && !(r->flags & rty::models::RESULT_RESTART))
                out.push_back(*r);
        }
        return p.wait_idle(0) && !out.empty();
    }));
    return out;
}

// While someone talks, the clip so far is shown as provisional text, longer each time; one final text ends it.
static void test_text_while_talking() {
    CountingEngine engine;
    Pipeline p(g_wnd, WM_RESULT, rty::logging::Logger("test"), L".");
    start(p, engine, 1);
    std::unique_ptr<rty::models::Result> first;  // a new run starts a new stream (#226)
    TEST_ASSERT_TRUE(becomes([&] {
        MSG msg;
        if (!first && PeekMessageW(&msg, g_wnd, WM_RESULT, WM_RESULT, PM_REMOVE))
            first.reset((rty::models::Result*)msg.lParam);
        return first != nullptr;
    }));
    TEST_ASSERT_EQUAL(rty::models::RESULT_CLEAR | rty::models::RESULT_RESTART, first->flags);
    auto results = hear_slowly(p);
    TEST_ASSERT_GREATER_THAN(3, (int)results.size());
    long long heard = 0, start_ms = results[0].start_ms;
    for (size_t i = 0; i < results.size(); ++i) {
        bool last = i + 1 == results.size();
        TEST_ASSERT_EQUAL(last ? rty::models::RESULT_FINAL : rty::models::RESULT_PARTIAL,
                          results[i].flags & ~(uint32_t)rty::models::RESULT_UNSURE);
        TEST_ASSERT_EQUAL(last ? 0 : 255, rty::models::unsure(results[i]));  // every update is new here
        TEST_ASSERT_EQUAL(start_ms, results[i].start_ms);
        TEST_ASSERT_GREATER_THAN(heard, std::stoll(results[i].text));
        heard = std::stoll(results[i].text);
    }
    TEST_ASSERT_EQUAL_STRING_MESSAGE(results.back().text.c_str(), p.take_heard().c_str(), "only the final text counts");
}

// A slow engine hears the growing clip less often: not again within twice its time.
static void test_slow_engine_gets_fewer_updates() {
    CountingEngine engine;
    engine.takes_ms = 200;  // within 500 ms: then the pipeline looks for the missing device again
    Pipeline p(g_wnd, WM_RESULT, rty::logging::Logger("test"), L".");
    start(p, engine, 1);
    hear_slowly(p);
    TEST_ASSERT_EQUAL(2, engine.runs);  // once while it grew, once whole
}

// A setting changed in mid-talk starts the detector over: what was said until then still becomes text.
static void test_new_settings_keep_the_growing_clip() {
    CountingEngine engine;
    Pipeline p(g_wnd, WM_RESULT, rty::logging::Logger("test"), L".");
    start(p, engine);
    auto s = talk();
    p.hear_for_test(s.data(), s.size() / 2);
    TEST_ASSERT_TRUE(p.wait_idle(10000));
    TEST_ASSERT_EQUAL(0, engine.runs);
    rty::audio::CfarConfig config;
    config.update_ms = 0, config.post_ms = 900;
    p.set_config(config);
    p.hear_for_test(s.data(), 800);
    TEST_ASSERT_TRUE(becomes([&] { return engine.runs == 1; }));
}

static void test_provisional_text_goes_when_nothing_was_said() {
    CountingEngine engine;
    engine.silent_end = true;
    Pipeline p(g_wnd, WM_RESULT, rty::logging::Logger("test"), L".");
    start(p, engine, 1);
    auto results = hear_slowly(p);
    TEST_ASSERT_GREATER_THAN(1, (int)results.size());
    TEST_ASSERT_EQUAL(rty::models::RESULT_PARTIAL, results.back().flags);
    TEST_ASSERT_EQUAL_STRING("", results.back().text.c_str());
}

void setUp(void) { g_wnd = CreateWindowW(L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr); }
void tearDown(void) { DestroyWindow(g_wnd); }

int main(int argc, char** argv) {
    if (UnityParseOptions(argc, argv) != 0) return 2;
    UNITY_BEGIN();
    RUN_TEST(test_stop_does_not_wait_for_the_engine);
    RUN_TEST(test_posted_result_is_dropped);
    RUN_TEST(test_result_times);
    RUN_TEST(test_start_again_while_busy);
    RUN_TEST(test_text_while_talking);
    RUN_TEST(test_slow_engine_gets_fewer_updates);
    RUN_TEST(test_new_settings_keep_the_growing_clip);
    RUN_TEST(test_provisional_text_goes_when_nothing_was_said);
    return UNITY_END();
}
