// Unit test for rty::audio::CaptureWorker with a fake device that opens and closes as slowly as the test wants
// (issue #178). No real devices, no sound.
#include "rty/core/capture_worker.h"
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include "rty_test.h"

using namespace rty::audio;
using Clock = std::chrono::steady_clock;

static int ms_since(Clock::time_point t) {
    return (int)std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t).count();
}

template <class F>
static bool becomes(F done) {
    for (auto end = Clock::now() + std::chrono::seconds(10); Clock::now() < end;
         std::this_thread::sleep_for(std::chrono::milliseconds(1)))
        if (done()) return true;
    return false;
}

// A device whose open and close wait until the test lets them go; it counts what happens. Shared with the worker's
// thread, which may outlive the test's worker.
struct Fake {
    std::atomic<bool> open_free{true}, close_free{true}, fail{false}, is_lost{false};
    std::atomic<int> opens{0}, closes{0}, inside{0}, most_inside{0};
    std::mutex mutex;
    Capture::Sink sink;  ///< the open device's
    std::string last;    ///< the device last opened

    CaptureWorker::Device device(std::shared_ptr<Fake> self) {
        auto enter = [self] {
            int n = ++self->inside;
            if (n > self->most_inside) self->most_inside = n;
        };
        return {[self, enter](const Device* dev, std::string& why, Capture::Sink s) {
                    enter();
                    while (!self->open_free) std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    ++self->opens;
                    --self->inside;
                    if (self->fail) return why = "no such device", false;
                    std::lock_guard<std::mutex> lock(self->mutex);
                    self->sink = std::move(s);
                    self->last = dev ? dev->name : "default";
                    self->is_lost = false;
                    return true;
                },
                [self, enter] {
                    enter();
                    while (!self->close_free) std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    ++self->closes;
                    --self->inside;
                },
                [self] { return self->is_lost.load(); }, [self] { self->is_lost = true; },
                [self] {
                    std::lock_guard<std::mutex> lock(self->mutex);
                    return self->last;
                }};
    }
    // Plays a sample on the open device, as its thread would.
    void play() {
        Capture::Sink s;
        {
            std::lock_guard<std::mutex> lock(mutex);
            s = sink;
        }
        float sample = 0.5f;
        if (s) s(&sample, 1);
    }
};

// The newest wish wins, and only its sink hears the device.
static void test_newest_wish_wins() {
    auto fake = std::make_shared<Fake>();
    std::atomic<int> heard_a{0}, heard_b{0};
    CaptureWorker worker(fake->device(fake));
    fake->open_free = false;
    Device mic{"Mic", false}, headset{"Headset", false};
    worker.want(&mic, [&](const float*, size_t) { ++heard_a; });
    TEST_ASSERT_TRUE(becomes([&] { return fake->inside == 1; }));
    worker.want(nullptr, [&](const float*, size_t) { ++heard_a; });  // skipped: a newer one comes before its turn
    auto wish = worker.want(&headset, [&](const float*, size_t) { ++heard_b; });
    TEST_ASSERT_TRUE(worker.state().opening_ms > 0);
    fake->open_free = true;
    TEST_ASSERT_TRUE(becomes([&] { return worker.state().recording; }));
    TEST_ASSERT_EQUAL(wish, worker.state().wish);
    ASSERT_STR("Headset", worker.state().name);
    TEST_ASSERT_EQUAL(2, fake->opens.load());  // Mic, then Headset: the default output never
    TEST_ASSERT_EQUAL(1, fake->most_inside.load());
    fake->play();
    TEST_ASSERT_EQUAL(0, heard_a.load());
    TEST_ASSERT_EQUAL(1, heard_b.load());
    worker.want_none();
    fake->play();  // its device may still be open: the sink isn't called any more
    TEST_ASSERT_EQUAL(1, heard_b.load());
    TEST_ASSERT_TRUE(becomes([&] { return CaptureWorker::all_idle(); }));
    TEST_ASSERT_EQUAL(2, fake->closes.load());
}

// Opening and closing never make the caller wait, even when they never end; the worker can go meanwhile.
static void test_never_waits() {
    auto fake = std::make_shared<Fake>();
    auto t = Clock::now();
    {
        CaptureWorker worker(fake->device(fake));
        fake->open_free = false;
        worker.want(nullptr, [](const float*, size_t) {});
        TEST_ASSERT_TRUE(becomes([&] { return fake->inside == 1; }));
        worker.want_none();
        worker.want(nullptr, [](const float*, size_t) {});
        TEST_ASSERT_FALSE(worker.state().recording);
        TEST_ASSERT_FALSE(CaptureWorker::all_idle());
    }
    TEST_ASSERT_LESS_THAN(1000, ms_since(t));
    fake->close_free = false;
    fake->open_free = true;  // the open ends after the worker is gone: its thread closes the device then
    TEST_ASSERT_TRUE(becomes([&] { return fake->inside == 1; }));
    TEST_ASSERT_FALSE(CaptureWorker::all_idle());
    fake->close_free = true;
    TEST_ASSERT_TRUE(becomes([&] { return CaptureWorker::all_idle(); }));
    TEST_ASSERT_EQUAL(1, fake->opens.load());
    TEST_ASSERT_EQUAL(1, fake->closes.load());
}

// A device that can't be opened, or that is lost, is opened again until it can be; the sink still hears it.
static void test_tries_again() {
    auto fake = std::make_shared<Fake>();
    std::atomic<int> heard{0};
    CaptureWorker worker(fake->device(fake));
    fake->fail = true;
    worker.want(nullptr, [&](const float*, size_t) { ++heard; });
    TEST_ASSERT_TRUE(becomes([&] { return !worker.state().why.empty(); }));
    ASSERT_STR("no such device", worker.state().why);
    TEST_ASSERT_TRUE(CaptureWorker::all_idle());  // waiting for a device isn't being busy: quitting doesn't wait
    fake->fail = false;
    TEST_ASSERT_TRUE(becomes([&] { return worker.state().recording; }));
    TEST_ASSERT_TRUE(fake->opens >= 2);
    int opens = fake->opens;
    worker.lose_for_test();
    TEST_ASSERT_TRUE(becomes([&] { return fake->opens > opens; }));
    TEST_ASSERT_TRUE(becomes([&] { return worker.state().recording; }));
    TEST_ASSERT_EQUAL(1, worker.state().losses);
    fake->play();
    TEST_ASSERT_EQUAL(1, heard.load());
}

RTY_TESTS(RUN_TEST(test_newest_wish_wins); RUN_TEST(test_never_waits); RUN_TEST(test_tries_again);)
