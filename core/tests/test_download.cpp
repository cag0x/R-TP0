// The model downloader: the hash, that a failed download says why and leaves nothing behind, and the rate and time
// left it shows. Downloads come from http_server.h on 127.0.0.1, so no internet.
#include <cstdio>
#include "http_server.h"
#include "rty/core/download.h"
#include "rty_test.h"

static const wchar_t* const DEST = L"build_tmp_download_test.bin";
static const wchar_t* const PART = L"build_tmp_download_test.bin.part";

static bool exists(const wchar_t* path) {
    FILE* f = _wfopen(path, L"rb");
    if (f) fclose(f);
    return f != nullptr;
}

// The served file's SHA-256.
static std::string served_sha256(uint64_t size) {
    rty::download::Sha256 sha;
    for (uint64_t i = 0; i < size; ++i) {
        uint8_t b = test_http::file_byte(i);
        sha.add(&b, 1);
    }
    return sha.hex();
}

static void test_sha256_known_value() {
    rty::download::Sha256 sha;
    sha.add("ab", 2);
    sha.add("c", 1);
    ASSERT_STR("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", sha.hex());
}

static void test_fetch_unreachable_says_why() {
    std::atomic<bool> stop{false};
    std::string why;
    TEST_ASSERT_FALSE(rty::download::fetch("http://127.0.0.1:1/model.bin", "00", DEST, nullptr, stop, why));
    TEST_ASSERT_TRUE(why.find("can't reach") != std::string::npos);
    TEST_ASSERT_FALSE(exists(DEST));
    TEST_ASSERT_FALSE(exists(PART));
}

static void fetch_whole(bool ranges) {
    const uint64_t size = 3 << 20;  // 4 parts when ranged: size / 1 MiB + 1
    test_http::Server server(size, 64 << 20, ranges);
    std::atomic<bool> stop{false};
    std::string why;
    _wremove(DEST);
    TEST_ASSERT_TRUE_MESSAGE(rty::download::fetch(server.url("m.bin"), served_sha256(size), DEST, nullptr, stop, why),
                             why.c_str());
    TEST_ASSERT_EQUAL(ranges ? 4 : 1, server.gets.load());
    TEST_ASSERT_FALSE(exists(PART));
    _wremove(DEST);
}

static void test_fetch_ranged_whole_and_checked() { fetch_whole(true); }
static void test_fetch_unranged_whole_and_checked() { fetch_whole(false); }

static void test_fetch_stopped_partway_leaves_nothing_then_starts_again() {
    const uint64_t size = 4 << 20;
    test_http::Server server(size, 4 << 20);  // a second for the whole file
    std::string sha = served_sha256(size);
    std::atomic<bool> stop{false};
    std::string why;
    uint64_t stopped_at = 0;
    _wremove(DEST);
    auto progress = [&](uint64_t got, uint64_t total) {
        if (got * 10 >= total * 3 && !stop) stopped_at = got, stop = true;  // cancel at 30%
    };
    TEST_ASSERT_FALSE(rty::download::fetch(server.url("m.bin"), sha, DEST, progress, stop, why));
    ASSERT_STR("stopped", why);
    TEST_ASSERT_TRUE(stopped_at > 0 && stopped_at < size);
    TEST_ASSERT_FALSE(exists(PART));
    TEST_ASSERT_FALSE(exists(DEST));
    stop = false;  // what the app does before the next download
    TEST_ASSERT_TRUE_MESSAGE(rty::download::fetch(server.url("m.bin"), sha, DEST, nullptr, stop, why), why.c_str());
    TEST_ASSERT_TRUE(exists(DEST));
    _wremove(DEST);
}

static void test_fetch_damaged_file_refused() {
    const uint64_t size = 2 << 20;
    test_http::Server server(size, 64 << 20);
    server.corrupt = true;
    std::atomic<bool> stop{false};
    std::string why;
    TEST_ASSERT_FALSE(rty::download::fetch(server.url("m.bin"), served_sha256(size), DEST, nullptr, stop, why));
    ASSERT_STR("the file is damaged (its SHA-256 doesn't match)", why);
    TEST_ASSERT_FALSE(exists(PART));
    TEST_ASSERT_FALSE(exists(DEST));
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

static void test_time_left_in_words() {
    const uint64_t MiB = 1 << 20;
    ASSERT_STR("about 2 minutes left", rty::download::time_left(0, 120 * MiB, MiB));        // 120 s
    ASSERT_STR("about 1 minute left", rty::download::time_left(30 * MiB, 100 * MiB, MiB));  // 70 s
    ASSERT_STR("less than a minute left", rty::download::time_left(90 * MiB, 100 * MiB, MiB));
    ASSERT_STR("", rty::download::time_left(10 * MiB, 0, MiB));        // no size
    ASSERT_STR("", rty::download::time_left(10 * MiB, 100 * MiB, 0));  // no rate yet
}

RTY_TESTS(RUN_TEST(test_sha256_known_value); RUN_TEST(test_fetch_unreachable_says_why);
          RUN_TEST(test_fetch_ranged_whole_and_checked); RUN_TEST(test_fetch_unranged_whole_and_checked);
          RUN_TEST(test_fetch_stopped_partway_leaves_nothing_then_starts_again);
          RUN_TEST(test_fetch_damaged_file_refused); RUN_TEST(test_rate_looks_back_a_few_seconds);
          RUN_TEST(test_describe_rate_and_time_left); RUN_TEST(test_time_left_in_words);)
