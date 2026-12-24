// What graphs keep (rty/graphs/store.h): the ring, the gaps, reading for a picture, and the memory limit.
#include "rty/graphs/store.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <new>
#include <thread>
#include <vector>
#include "rty_test.h"

using namespace rty::graphs;

static std::atomic<int> g_allocations{0};
static std::atomic<bool> g_no_memory{false}, g_no_ring{false};
static std::atomic<int64_t> g_pages{0};  // bytes in pages: the only large blocks here

static bool is_page(std::size_t size) { return size > 60000 && size <= 65536; }

void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    ++g_allocations;
    if (g_no_memory) return nullptr;
    if (is_page(size)) g_pages += size;
    return std::malloc(size);
}
void* operator new(std::size_t size) {
    void* p = operator new(size, std::nothrow);
    if (!p) throw std::bad_alloc();
    return p;
}
// A store's own: it's aligned.
void* operator new(std::size_t size, std::align_val_t align, const std::nothrow_t&) noexcept {
    ++g_allocations;
    return g_no_memory || g_no_ring ? nullptr : operator new(size, align);
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t size) noexcept {
    if (is_page(size)) g_pages -= size;
    std::free(p);
}

static constexpr uint64_t MB = 1 << 20;
static uint64_t plenty() { return 16384 * MB; }

// Sends seconds of a 16 kHz sound in 20 ms blocks, all values the same, drained as the app would.
static void sound(Stores& all, const std::vector<Store*>& to, double from, double seconds, float value = 0.5f) {
    std::vector<float> block(320, value);
    for (int i = 0; i < seconds * 50; ++i) {
        for (Store* s : to) s->plot(from + i * 0.02, block.data(), block.size(), 16000);
        if (i % 2) all.drain();
    }
    all.drain();
}

static void test_single_values_come_back() {
    Stores all(plenty);
    auto s = all.add();
    for (int i = 0; i < 100; ++i) s->plot(i * 0.01, float(i));
    all.drain();
    View v;
    s->read(0.195, 0.405, 1000, v);
    TEST_ASSERT_EQUAL(23, v.points.size());  // 20 to 40, one before and one after
    for (size_t i = 0; i < v.points.size(); ++i) {
        TEST_ASSERT_DOUBLE_WITHIN(1e-4, 0.19 + i * 0.01, v.points[i].t);
        TEST_ASSERT_EQUAL_FLOAT(19 + i, v.points[i].low);
        TEST_ASSERT_EQUAL_FLOAT(19 + i, v.points[i].high);
        TEST_ASSERT_EQUAL(i > 0, v.points[i].joined);
    }
    TEST_ASSERT_EQUAL(0, v.gaps.size());
    s->read(2, 1, 100, v);  // nothing to show
    s->read(0, 1, 0, v);
    TEST_ASSERT_EQUAL(0, v.points.size());
}

// One high and one low sample in 10 s of sound are in the right column, however far it's zoomed out.
static void test_zoomed_out_keeps_the_peaks() {
    Stores all(plenty);
    auto s = all.add();
    std::vector<float> block(320);
    for (int i = 0; i < 500; ++i) {
        for (float& x : block) x = 0;
        if (i == 250) block[7] = 0.9f, block[300] = -0.8f;  // 5.0004 s and 5.0188 s
        s->plot(i * 0.02, block.data(), block.size(), 16000);
        all.drain();
    }
    View v;
    for (int columns : {10, 99, 1000}) {
        s->read(0, 10, columns, v);
        TEST_ASSERT_TRUE(v.points.size() <= size_t(columns) + 2);
        TEST_ASSERT_TRUE(v.points.size() >= size_t(columns));
        float low = 0, high = 0;
        for (const Point& p : v.points) {
            low = std::min(low, p.low), high = std::max(high, p.high);
            if (p.high > 0.5f) TEST_ASSERT_DOUBLE_WITHIN(10.0 / columns, 5.0004, p.t);
        }
        TEST_ASSERT_EQUAL_FLOAT(-0.8f, low);
        TEST_ASSERT_EQUAL_FLOAT(0.9f, high);
    }
}

static void test_a_pause_is_a_gap() {
    Stores all(plenty);
    auto s = all.add();
    sound(all, {s.get()}, 0, 1);
    sound(all, {s.get()}, 3, 1);
    View v;
    s->read(0, 4, 400, v);
    TEST_ASSERT_EQUAL(1, v.gaps.size());
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 1, v.gaps[0].from);
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 3, v.gaps[0].to);
    TEST_ASSERT_EQUAL_UINT64(0, v.gaps[0].lost);
    int starts = 0;
    for (const Point& p : v.points) starts += !p.joined;
    TEST_ASSERT_EQUAL(2, starts);
}

// Nobody drains: the ring fills, what follows is counted, and the hole is shown where it is.
static void test_a_full_ring_is_data_lost() {
    Stores all(plenty);
    auto s = all.add();
    std::vector<float> block(320, 0.5f);
    for (int i = 0; i < 150; ++i) s->plot(i * 0.02, block.data(), block.size(), 16000);  // 3 s
    TEST_ASSERT_EQUAL_UINT64(150 * 320 - 32768 / 320 * 320, s->lost());
    all.drain();
    s->plot(3, block.data(), block.size(), 16000);
    all.drain();
    View v;
    s->read(0, 4, 100, v);
    TEST_ASSERT_EQUAL(1, v.gaps.size());
    TEST_ASSERT_EQUAL_UINT64(s->lost(), v.gaps[0].lost);
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 2.04, v.gaps[0].from);
    TEST_ASSERT_DOUBLE_WITHIN(0.001, 3, v.gaps[0].to);
}

static void test_wrong_calls_are_refused() {
    Stores all(plenty);
    auto s = all.add();
    std::vector<float> two(2), many(101), huge(32769);
    s->plot(1, 1);
    s->plot(1, 2);    // the same time again
    s->plot(0.5, 2);  // back
    s->plot(NAN, 2);
    s->plot(INFINITY, 2);
    s->plot(2, two.data(), 2, 0);  // no rate
    s->plot(2, two.data(), 2, NAN);
    s->plot(2, many.data(), 101, 100);            // more than a second
    s->plot(2, huge.data(), huge.size(), 48000);  // more than the ring holds
    TEST_ASSERT_EQUAL_UINT64(4 + 2 + 2 + 101 + 32769, s->refused());
    s->plot(2, NAN);  // a hole, not refused
    s->plot(2.01, 3);
    s->show(false);
    s->plot(4, 4);
    all.drain();
    View v;
    s->read(0, 5, 500, v);
    TEST_ASSERT_EQUAL(2, v.points.size());
    TEST_ASSERT_EQUAL_FLOAT(3, v.points[1].low);
    TEST_ASSERT_FALSE(v.points[1].joined);  // the NaN before it interrupts the line
    TEST_ASSERT_EQUAL_UINT64(0, s->lost());
}

static void test_old_values_go() {
    Stores all(plenty);
    auto fast = all.add(), slow = all.add();
    all.keep(10);
    for (int i = 0; i < 30; ++i) {
        sound(all, {fast.get()}, i, 1);
        slow->plot(i, float(i));
    }
    all.drain();
    TEST_ASSERT_EQUAL_DOUBLE(10, all.fits());
    View v;
    for (Store* s : {fast.get(), slow.get()}) {  // slow's values share one page: still only the last 10 s show
        s->read(0, 30, 300, v);
        TEST_ASSERT_DOUBLE_WITHIN(1.01, 20.5, v.points[0].t);
        TEST_ASSERT_DOUBLE_WITHIN(1.01, 29.5, v.points.back().t);
    }
    uint64_t before = all.used();
    all.keep(1);  // becomes 5
    TEST_ASSERT_EQUAL_DOUBLE(5, all.fits());
    TEST_ASSERT_TRUE(all.used() < before);
    all.keep(1e9);
    TEST_ASSERT_EQUAL_DOUBLE(3600, all.fits());
}

// Many graphs never get past the limit, also after it's changed, and all of them start at the same time.
static void test_limit_holds_for_all_together() {
    Stores all(plenty);
    TEST_ASSERT_EQUAL_UINT64(Stores::MIN_LIMIT, all.limit(1));
    std::vector<std::unique_ptr<Store>> stores;
    std::vector<Store*> to;
    for (int i = 0; i < 20; ++i) stores.push_back(all.add()), to.push_back(stores.back().get());
    for (uint64_t limit : {20 * MB, 40 * MB, 25 * MB}) {
        TEST_ASSERT_EQUAL_UINT64(limit, all.limit(limit));
        TEST_ASSERT_TRUE(all.used() <= limit);
        static double t = 0;
        for (int i = 0; i < 40; ++i, ++t) {
            sound(all, to, t, 1);
            TEST_ASSERT_TRUE(all.used() <= limit);
        }
        TEST_ASSERT_TRUE(all.used() > limit * 9 / 10);
        double fits = all.fits();
        TEST_ASSERT_TRUE(fits > 5 && fits < 40);
        View v;
        for (Store* s : to) {
            s->read(0, t, 10000, v);
            TEST_ASSERT_DOUBLE_WITHIN(0.02, t - fits, v.points[0].t);
        }
    }
    while (auto s = all.add()) stores.push_back(std::move(s));  // rings count too
    TEST_ASSERT_TRUE(all.used() <= 25 * MB);
    sound(all, {to[0]}, 200, 1);
    double fits = all.fits();
    TEST_ASSERT_TRUE(!all.add());  // no room for one more ring: what's there stays
    TEST_ASSERT_EQUAL_DOUBLE(fits, all.fits());
    stores.clear();
    TEST_ASSERT_EQUAL_UINT64(0, all.used());
}

// The PC runs low: the limit goes down at the next drain, though nothing grows, and comes back with the memory.
static void test_limit_follows_the_free_memory() {
    static int64_t pc;  // the memory for us and what's free
    static int64_t before;
    before = g_pages;
    pc = 200 * MB;
    Stores all([] { return uint64_t(std::max<int64_t>(0, pc - (g_pages - before))); });
    TEST_ASSERT_EQUAL_UINT64(100 * MB, all.limit(500 * MB));
    auto s = all.add();
    sound(all, {s.get()}, 0, 300);
    TEST_ASSERT_TRUE(all.used() > 18 * MB);
    TEST_ASSERT_EQUAL_DOUBLE(300, all.fits());
    pc = 24 * MB;  // half of it is ours
    all.drain();
    TEST_ASSERT_TRUE(all.used() <= 12.2 * MB);
    TEST_ASSERT_TRUE(all.used() > 11.8 * MB);  // and no more went than had to
    TEST_ASSERT_TRUE(all.fits() < 200);
    pc = 200 * MB;
    sound(all, {s.get()}, 300, 300);
    TEST_ASSERT_EQUAL_DOUBLE(300, all.fits());
}

static void test_failed_allocation_is_survived() {
    Stores all(plenty);
    auto s = all.add();
    sound(all, {s.get()}, 0, 5);
    uint64_t used = all.used();
    std::vector<float> block(320, 0.5f);
    g_no_memory = true;
    bool none = !all.add();
    for (int i = 250; i < 1000; ++i) {
        s->plot(i * 0.02, block.data(), block.size(), 16000);
        all.drain();
    }
    g_no_memory = false;
    TEST_ASSERT_TRUE(none);
    g_no_ring = true;
    TEST_ASSERT_TRUE(!all.add());
    g_no_ring = false;
    TEST_ASSERT_EQUAL_UINT64(used, all.used());
    TEST_ASSERT_EQUAL_UINT64(0, s->lost());  // the oldest went instead
    TEST_ASSERT_TRUE(all.fits() > 3 && all.fits() < 7);
}

static void test_plot_allocates_nothing() {
    Stores all(plenty);
    auto s = all.add();
    std::vector<float> block(320, 0.5f);
    int before = g_allocations;
    for (int i = 0; i < 200; ++i) s->plot(i * 0.02, block.data(), block.size(), 16000);
    TEST_ASSERT_EQUAL(before, g_allocations);
}

// Infinite values are values: one left of the picture comes along once.
static void test_infinite_before_the_picture() {
    Stores all(plenty);
    auto s = all.add();
    for (int i = 0; i < 100; ++i) s->plot(i * 0.01, i == 19 ? INFINITY : 1.f);
    all.drain();
    View v;
    s->read(0.195, 0.605, 1000, v);
    TEST_ASSERT_EQUAL(43, v.points.size());
    for (size_t i = 1; i < v.points.size(); ++i) TEST_ASSERT_TRUE(v.points[i].t > v.points[i - 1].t);
}

// Rounding puts the first value a hair left of the edge, and the one before is NaN (Ben's case).
static void test_value_on_the_edge() {
    Stores all(plenty);
    auto s = all.add();
    std::vector<float> block(16000, 0.5f);
    block[4255] = NAN;
    s->plot(0.1, block.data(), block.size(), 16000);
    all.drain();
    View v;
    const double from = 0.36600001263432208;
    s->read(from, from + 0.01, 100, v);
    TEST_ASSERT_EQUAL(101, v.points.size());  // one a column, and one after
    TEST_ASSERT_FALSE(v.points[0].joined);
}

// The audio thread writes while the graph thread drains and a window reads: every value arrives once, in order, or is
// counted as lost.
static void test_writer_and_reader_at_once() {
    Stores all(plenty);
    auto s = all.add();
    constexpr int BLOCKS = 20000;
    std::atomic<bool> done{false};
    std::thread writer([&] {
        std::vector<float> block(160);
        for (int i = 0; i < BLOCKS; ++i) {
            for (size_t k = 0; k < block.size(); ++k) block[k] = float(i * 160 + k);  // exact in a float
            s->plot(i * 0.01, block.data(), block.size(), 16000);
            if (i % 64 == 0) std::this_thread::yield();
        }
        done = true;
    });
    View v;
    bool in_order = true;
    auto check = [&](double from, double to) {
        s->read(from, to, 1000, v);
        for (const Point& p : v.points) in_order &= std::fabs(p.low - p.t * 16000) < 1;
    };
    while (!done) {
        all.drain();
        check(0, BLOCKS * 0.01);
    }
    writer.join();
    all.drain();
    check(0, BLOCKS * 0.01);
    TEST_ASSERT_TRUE(in_order);
    TEST_ASSERT_EQUAL_UINT64(0, s->refused());
    uint64_t kept = 0;
    for (int i = 0; i < BLOCKS; ++i) {  // each value a point of its own
        s->read(i * 0.01 - 0.00001, (i + 1) * 0.01 - 0.00004, 100000, v);
        for (const Point& p : v.points) kept += p.t > i * 0.01 - 0.00001 && p.t < (i + 1) * 0.01 - 0.00004;
    }
    TEST_ASSERT_EQUAL_UINT64(uint64_t(BLOCKS) * 160, kept + s->lost());
}

RTY_TESTS(RUN_TEST(test_single_values_come_back); RUN_TEST(test_zoomed_out_keeps_the_peaks);
          RUN_TEST(test_a_pause_is_a_gap); RUN_TEST(test_a_full_ring_is_data_lost);
          RUN_TEST(test_wrong_calls_are_refused); RUN_TEST(test_old_values_go);
          RUN_TEST(test_limit_holds_for_all_together); RUN_TEST(test_limit_follows_the_free_memory);
          RUN_TEST(test_failed_allocation_is_survived); RUN_TEST(test_plot_allocates_nothing);
          RUN_TEST(test_infinite_before_the_picture); RUN_TEST(test_value_on_the_edge);
          RUN_TEST(test_writer_and_reader_at_once);)
