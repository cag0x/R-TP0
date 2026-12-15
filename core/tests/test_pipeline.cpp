// Unit test for the live pipeline with an engine that is busy for as long as the test wants: stopping never waits for
// it, a stopped run's results are told apart, and the engine gets one clip at a time. No sound and no audio device.
#include "rty/app/pipeline.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <vector>
#include "rty_test.h"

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

// 1 s of near silence, 1 s of syllables, 2 s of near silence: one clip.
static std::vector<float> talk() {
    std::vector<float> s(16000 * 4);
    uint32_t seed = 1;
    for (size_t i = 0; i < s.size(); ++i) {
        seed = seed * 1664525 + 1013904223;
        s[i] = 0.0005f * ((seed >> 8) / 8388608.0f - 1);
        if (i >= 16000 && i < 32000 && i % 4000 < 2400) s[i] += 0.2f * (float)std::sin(0.3927 * (double)i);
    }
    return s;
}

// Listens to a device that doesn't exist: the audio comes from hear_for_test() only.
static void start(Pipeline& p, rty::models::Engine& engine) {
    rty::audio::Device none;
    none.name = "no such device";
    std::string why;
    TEST_ASSERT_TRUE(p.start(&engine, &none, rty::audio::CfarConfig(), why));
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

void setUp(void) { g_wnd = CreateWindowW(L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr); }
void tearDown(void) { DestroyWindow(g_wnd); }

int main(int argc, char** argv) {
    if (UnityParseOptions(argc, argv) != 0) return 2;
    UNITY_BEGIN();
    RUN_TEST(test_stop_does_not_wait_for_the_engine);
    RUN_TEST(test_posted_result_is_dropped);
    RUN_TEST(test_start_again_while_busy);
    return UNITY_END();
}
