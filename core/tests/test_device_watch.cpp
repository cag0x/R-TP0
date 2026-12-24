// Unit test for rty::audio::DeviceWatch, with a device list that answers late or never (issue #178). No real devices.
#include "rty/core/device_watch.h"
#include <atomic>
#include <chrono>
#include <future>
#include <thread>
#include "rty_test.h"

using namespace rty::audio;
using Clock = std::chrono::steady_clock;

static int ms_since(Clock::time_point t) {
    return (int)std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - t).count();
}

// Each listing is told and can be taken once.
static void test_lists_again_and_again() {
    std::atomic<int> listings{0}, told{0};
    {
        DeviceWatch watch([&] { ++told; },
                          [&](std::string& why) {
                              why = "no MME";
                              return std::vector<Device>{{"Mic " + std::to_string(++listings), false}};
                          },
                          20);
        auto first = watch.take(5000);
        TEST_ASSERT_TRUE(first.has_value());
        ASSERT_STR("no MME", first->why);
        ASSERT_STR("Mic ", first->devices.at(0).name.substr(0, 4));
        auto second = watch.take(5000);
        TEST_ASSERT_TRUE(second.has_value());
        TEST_ASSERT_TRUE(first->devices[0].name != second->devices.at(0).name);
        TEST_ASSERT_GREATER_THAN(1, told.load());
    }
    int after = told;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    TEST_ASSERT_EQUAL(after, told.load());  // not called any more
}

// The list never answers: nobody waits for it longer than they want, no second listing starts, and the watch ends at
// once. The promise is answered at the end, so that the thread can go.
static void test_never_waits_for_a_stuck_list() {
    auto answer = std::make_shared<std::promise<void>>();
    auto listings = std::make_shared<std::atomic<int>>(0);
    auto told = std::make_shared<std::atomic<int>>(0);
    auto t = Clock::now();
    {
        DeviceWatch watch([told] { ++*told; },
                          [answer, listings](std::string&) {
                              ++*listings;
                              answer->get_future().wait();
                              return std::vector<Device>{};
                          },
                          1);
        TEST_ASSERT_FALSE(watch.take().has_value());
        TEST_ASSERT_FALSE(watch.take(100).has_value());
        TEST_ASSERT_EQUAL(1, listings->load());
    }
    TEST_ASSERT_LESS_THAN(2000, ms_since(t));
    answer->set_value();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    TEST_ASSERT_EQUAL(0, told->load());  // it answered after the watch was gone
    TEST_ASSERT_EQUAL(1, listings->load());
}

RTY_TESTS(RUN_TEST(test_lists_again_and_again); RUN_TEST(test_never_waits_for_a_stuck_list);)
