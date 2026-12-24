// The model downloader: the hash, that a failed download says why, that it goes on where it stopped or starts over, and
// the rate and time left it shows. Downloads come from http_server.h on 127.0.0.1, so no internet.
#include <windows.h>
#include <filesystem>
#include <share.h>
#include <cstdio>
#include <memory>
#include "http_server.h"
#include "rty/core/download.h"
#include "rty_test.h"

// Each test is a process of its own, and ctest -j runs several at once: each has its own files, by its process id.
static const std::wstring g_dest = L"build_tmp_download_test-" + std::to_wstring(GetCurrentProcessId()) + L".bin";
static const std::wstring g_part = g_dest + L".part", g_record = g_part + L".json";
static const wchar_t* const DEST = g_dest.c_str();
static const wchar_t* const PART = g_part.c_str();
static const wchar_t* const RECORD = g_record.c_str();

static bool exists(const wchar_t* path) {
    FILE* f = _wfopen(path, L"rb");
    if (f) fclose(f);
    return f != nullptr;
}

// Nothing left of an earlier test, which may have failed halfway.
static void clean() {
    for (auto* path : {DEST, PART, RECORD}) _wremove(path);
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
    clean();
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
    clean();
    TEST_ASSERT_TRUE_MESSAGE(rty::download::fetch(server.url("m.bin"), served_sha256(size), DEST, nullptr, stop, why),
                             why.c_str());
    TEST_ASSERT_EQUAL(ranges ? 4 : 1, server.gets.load());
    TEST_ASSERT_FALSE(exists(PART));
    _wremove(DEST);
}

static void test_fetch_ranged_whole_and_checked() { fetch_whole(true); }
static void test_fetch_unranged_whole_and_checked() { fetch_whole(false); }

static const uint64_t FILE_SIZE = 4 << 20;
static const char* const CHANGED = "the file on the server has changed";
static const char* const DAMAGED = "the part downloaded before is damaged";
static const char* const NO_RANGES = "the server can't continue a download";

// Downloads FILE_SIZE bytes from server and cancels at 30%: what's there stays, with its record.
static void stop_at_30(test_http::Server& server) {
    clean();
    std::atomic<bool> stop{false};
    std::string why;
    auto progress = [&](uint64_t got, uint64_t total) { stop = stop || got * 10 >= total * 3; };
    TEST_ASSERT_FALSE(rty::download::fetch(server.url("m.bin"), served_sha256(FILE_SIZE), DEST, progress, stop, why));
    ASSERT_STR("stopped", why);
    TEST_ASSERT_TRUE(exists(PART));
    TEST_ASSERT_TRUE(exists(RECORD));
    TEST_ASSERT_FALSE(exists(DEST));
}

// Downloads the whole file after an earlier attempt: over is why it starts over, "" if it goes on, then only the rest
// is asked for. Nothing but the file is left.
static void fetch_rest(test_http::Server& server, const char* over) {
    std::atomic<bool> stop{false};
    std::string why, said = "not called";
    uint64_t from = 0, asked = server.asked;
    auto begun = [&](uint64_t have, const std::string& why_over) { from = have, said = why_over; };
    TEST_ASSERT_TRUE_MESSAGE(
        rty::download::fetch(server.url("m.bin"), served_sha256(FILE_SIZE), DEST, nullptr, stop, why, begun),
        why.c_str());
    ASSERT_STR(over, said);
    if (*over)
        TEST_ASSERT_EQUAL_UINT64(0, from);
    else
        TEST_ASSERT_TRUE(from * 10 >= FILE_SIZE * 3 && from < FILE_SIZE);
    TEST_ASSERT_EQUAL_UINT64(FILE_SIZE - from, server.asked - asked);
    TEST_ASSERT_TRUE(exists(DEST));
    TEST_ASSERT_FALSE(exists(PART));
    TEST_ASSERT_FALSE(exists(RECORD));
    clean();
}

static void test_fetch_goes_on_after_cancel() {
    test_http::Server server(FILE_SIZE, 4 << 20);  // 1 s for the whole file over one connection, 5 at once
    stop_at_30(server);
    fetch_rest(server, "");
}

// The connection breaks partway; the file is the same on another address later (a mirror, a new redirect).
static void test_fetch_goes_on_after_breaking_off() {
    clean();
    std::atomic<bool> stop{false};
    std::string why;
    auto server = std::make_unique<test_http::Server>(FILE_SIZE, 1 << 20);
    auto progress = [&](uint64_t got, uint64_t total) {
        if (server && got * 10 >= total * 3) server.reset();
    };
    TEST_ASSERT_FALSE(rty::download::fetch(server->url("m.bin"), served_sha256(FILE_SIZE), DEST, progress, stop, why));
    TEST_ASSERT_TRUE_MESSAGE(why.rfind("the download broke off", 0) == 0, why.c_str());
    test_http::Server again(FILE_SIZE, 64 << 20);
    fetch_rest(again, "");
}

// The app was killed: the files are as they were in the middle of the download, up to a second behind.
static void test_fetch_goes_on_after_a_crash() {
    clean();
    const std::wstring part = std::wstring(PART) + L".copy", record = std::wstring(RECORD) + L".copy";
    test_http::Server server(FILE_SIZE, 256 << 10);  // 5 ranges of 0.8 MB: 3 s
    std::atomic<bool> stop{false};
    std::string why;
    auto progress = [&](uint64_t got, uint64_t total) {
        if (stop || got * 10 < total * 8) return;
        stop = CopyFileW(RECORD, record.c_str(), FALSE) && CopyFileW(PART, part.c_str(), FALSE);
    };
    TEST_ASSERT_FALSE(rty::download::fetch(server.url("m.bin"), served_sha256(FILE_SIZE), DEST, progress, stop, why));
    ASSERT_STR("stopped", why);
    TEST_ASSERT_TRUE(MoveFileExW(record.c_str(), RECORD, MOVEFILE_REPLACE_EXISTING));
    TEST_ASSERT_TRUE(MoveFileExW(part.c_str(), PART, MOVEFILE_REPLACE_EXISTING));
    fetch_rest(server, "");
}

// A login page comes instead of the file: none of it is kept, and what was there before still is.
static void test_fetch_keeps_no_login_page() {
    test_http::Server server(FILE_SIZE, 4 << 20);
    std::atomic<bool> stop{false};
    std::string why;
    const std::string sha = served_sha256(FILE_SIZE);
    const char* text = "the download broke off (the server sent something else)";
    clean();
    server.page = true;
    TEST_ASSERT_FALSE(rty::download::fetch(server.url("m.bin"), sha, DEST, nullptr, stop, why));
    ASSERT_STR(text, why);
    TEST_ASSERT_FALSE(exists(PART));
    server.page = false;
    stop_at_30(server);
    server.page = true;
    TEST_ASSERT_FALSE(rty::download::fetch(server.url("m.bin"), sha, DEST, nullptr, stop, why));
    ASSERT_STR(text, why);
    server.page = false;
    fetch_rest(server, "");
}

static void test_fetch_starts_over_without_ranges() {
    test_http::Server server(FILE_SIZE, 4 << 20), unranged(FILE_SIZE, 64 << 20, false);
    stop_at_30(server);
    fetch_rest(unranged, NO_RANGES);
}

static void test_fetch_starts_over_when_the_file_changed() {
    test_http::Server server(FILE_SIZE, 4 << 20);
    stop_at_30(server);
    server.version = 2;
    fetch_rest(server, CHANGED);
}

// No record, a record that isn't one, one whose ranges don't cover the file, and a .part shorter than its record says.
static void test_fetch_starts_over_when_the_part_is_damaged() {
    test_http::Server server(FILE_SIZE, 4 << 20);
    stop_at_30(server);
    _wremove(RECORD);
    fetch_rest(server, DAMAGED);

    for (const char* text : {"", "{\"size\": 41", "[]", "{\"ranges\": [[0, \"x\", 3]]}"}) {
        stop_at_30(server);
        FILE* f = _wfopen(RECORD, L"wb");
        fputs(text, f);
        fclose(f);
        fetch_rest(server, DAMAGED);
    }

    stop_at_30(server);
    FILE* f = _wfopen(RECORD, L"rb");
    char text[4096] = "";
    size_t n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    std::string record(text, n);
    size_t first = record.find("[["), next = record.find("],[", first);
    TEST_ASSERT_TRUE(first != std::string::npos && next != std::string::npos);
    record.erase(first + 1, next + 2 - first - 1);  // without its first range
    f = _wfopen(RECORD, L"wb");
    fputs(record.c_str(), f);
    fclose(f);
    fetch_rest(server, DAMAGED);

    stop_at_30(server);
    f = _wfopen(PART, L"wb");
    fclose(f);
    fetch_rest(server, DAMAGED);
}

static void test_fetch_damaged_file_refused() {
    clean();
    const uint64_t size = 2 << 20;
    test_http::Server server(size, 64 << 20);
    server.corrupt = true;
    std::atomic<bool> stop{false};
    std::string why;
    TEST_ASSERT_FALSE(rty::download::fetch(server.url("m.bin"), served_sha256(size), DEST, nullptr, stop, why));
    ASSERT_STR("the file is damaged (its SHA-256 doesn't match)", why);
    TEST_ASSERT_FALSE(exists(PART));  // not kept: going on from it would fail the same way
    TEST_ASSERT_FALSE(exists(RECORD));
    TEST_ASSERT_FALSE(exists(DEST));
}

// #234: the file is whole and checked, but another program holds the old one open, so it can't be put in place. The
// .part is kept, and the next fetch only checks it again and renames it: nothing is downloaded twice.
static void test_fetch_keeps_a_checked_file_it_cant_put_in_place() {
    clean();
    const uint64_t size = 2 << 20;
    test_http::Server server(size, 64 << 20);
    std::atomic<bool> stop{false};
    std::string why;
    FILE* held = _wfsopen(DEST, L"wb", _SH_DENYRW);
    TEST_ASSERT_NOT_NULL(held);
    bool ok = rty::download::fetch(server.url("m.bin"), served_sha256(size), DEST, nullptr, stop, why);
    fclose(held);
    TEST_ASSERT_FALSE(ok);
    TEST_ASSERT_TRUE_MESSAGE(why.rfind("can't rename", 0) == 0, why.c_str());
    TEST_ASSERT_TRUE_MESSAGE(exists(PART) && exists(RECORD), "the checked download is kept for the next try");
    const uint64_t asked = server.asked;
    TEST_ASSERT_TRUE_MESSAGE(rty::download::fetch(server.url("m.bin"), served_sha256(size), DEST, nullptr, stop, why),
                             why.c_str());
    TEST_ASSERT_EQUAL_UINT64(0, server.asked - asked);  // nothing fetched again
    TEST_ASSERT_TRUE(exists(DEST));
    TEST_ASSERT_FALSE(exists(PART) || exists(RECORD));
    clean();
}

// What an unfinished download left goes, but not before its time; without one there's nothing to do.
static void test_discard() {
    test_http::Server server(FILE_SIZE, 4 << 20);
    stop_at_30(server);
    TEST_ASSERT_FALSE(rty::download::discard(DEST, std::chrono::hours(1)));
    TEST_ASSERT_TRUE(exists(PART) && exists(RECORD));
    std::filesystem::last_write_time(PART, std::filesystem::file_time_type::clock::now() - std::chrono::hours(2));
    TEST_ASSERT_TRUE(rty::download::discard(DEST, std::chrono::hours(1)));
    TEST_ASSERT_FALSE(exists(PART) || exists(RECORD));
    TEST_ASSERT_FALSE(rty::download::discard(DEST));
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
          RUN_TEST(test_fetch_goes_on_after_cancel); RUN_TEST(test_fetch_goes_on_after_breaking_off);
          RUN_TEST(test_fetch_goes_on_after_a_crash); RUN_TEST(test_fetch_keeps_no_login_page);
          RUN_TEST(test_fetch_starts_over_without_ranges); RUN_TEST(test_fetch_starts_over_when_the_file_changed);
          RUN_TEST(test_fetch_starts_over_when_the_part_is_damaged); RUN_TEST(test_fetch_damaged_file_refused);
          RUN_TEST(test_fetch_keeps_a_checked_file_it_cant_put_in_place); RUN_TEST(test_discard);
          RUN_TEST(test_rate_looks_back_a_few_seconds); RUN_TEST(test_describe_rate_and_time_left);
          RUN_TEST(test_time_left_in_words);)
