// The model downloader: the hash, and that a failed download says why and leaves nothing behind.
#include <cstdio>
#include "core/download.h"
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

RTY_TESTS(RUN_TEST(test_sha256_known_value);
          RUN_TEST(test_fetch_unreachable_says_why);)
