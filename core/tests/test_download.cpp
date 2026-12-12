// The model downloader: the hash, that a failed download says why and leaves nothing behind, and the rate and time
// left it shows.
#include <cstdio>
#include "rty/core/download.h"
#include "rty_test.h"

static void test_sha256_known_value() {
    rty::download::Sha256 sha;
    sha.add("ab", 2);
    sha.add("c", 1);
    ASSERT_STR("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", sha.hex());
}

static void test_fetch_unreachable_says_why() {
    std::atomic<bool> stop{false};
    std::string why;
    const wchar_t* dest = L"build_tmp_download_test.bin";
    TEST_ASSERT_FALSE(rty::download::fetch("http://127.0.0.1:1/model.bin", "00", dest, nullptr, stop, why));
    TEST_ASSERT_TRUE(why.find("can't reach") != std::string::npos);
    TEST_ASSERT_NULL(_wfopen(dest, L"rb"));
    TEST_ASSERT_NULL(_wfopen(L"build_tmp_download_test.bin.part", L"rb"));
}

static void test_rate_looks_back_a_few_seconds() {
    rty::download::Rate rate(5);
    TEST_ASSERT_EQUAL_DOUBLE(0, rate.bytes_per_second());
    rate.add(0, 0);
    rate.add(0.1, 1000);  // too soon to say
    TEST_ASSERT_EQUAL_DOUBLE(0, rate.bytes_per_second());
    for (int s = 1; s <= 10; ++s) rate.add(s, s * 1000);  // 1000 B/s for 10 s
    TEST_ASSERT_EQUAL_DOUBLE(1000, rate.bytes_per_second());
    for (int s = 11; s <= 15; ++s) rate.add(s, 10000 + (s - 10) * 3000);  // then 3000 B/s: only the last 5 s count
    TEST_ASSERT_EQUAL_DOUBLE(3000, rate.bytes_per_second());
}

static void test_describe_rate_and_time_left() {
    const uint64_t MiB = 1 << 20;
    // 799.5 MB still to come at 12.3 MB/s: 65 s.
    ASSERT_STR("45% of 1462 MB, 12.3 MB/s, about 1 min 05 s left",
               rty::download::describe(1462 * MiB - 1599 * MiB / 2, 1462 * MiB, 12.3 * MiB));
    ASSERT_STR("50% of 100 MB, 1.0 MB/s, about 50 s left", rty::download::describe(50 * MiB, 100 * MiB, MiB));
    ASSERT_STR("0% of 7200 MB, 1.0 MB/s, about 2 h 00 min left", rty::download::describe(0, 7200 * MiB, MiB));
    ASSERT_STR("120 MB, 2.0 MB/s, time left unknown", rty::download::describe(120 * MiB, 0, 2 * MiB));
    ASSERT_STR("10% of 100 MB", rty::download::describe(10 * MiB, 100 * MiB, 0));
}

RTY_TESTS(RUN_TEST(test_sha256_known_value); RUN_TEST(test_fetch_unreachable_says_why);
          RUN_TEST(test_rate_looks_back_a_few_seconds); RUN_TEST(test_describe_rate_and_time_left);)
