#pragma once
// Unit tests use Unity (third_party/unity). A test file has test_* functions and ends with RTY_TESTS(RUN_TEST(...)...).
// CMake registers each RUN_TEST as its own ctest test, run alone with `-n <name>` (a substring match: no test's name
// may contain another's, which CMake checks).
#include <string>
#include "unity.h"

// Unity applies -n only in its generated runners; ours call RUN_TEST directly, so it checks the filter here.
#undef RUN_TEST
#define RUN_TEST(func)                                                 \
    do {                                                               \
        Unity.CurrentTestName = #func;                                 \
        if (UnityTestMatches()) UnityDefaultTestRun(func, #func, __LINE__); \
    } while (0)

// std::string-friendly string compare: shows both strings on failure.
#define ASSERT_STR(want, got) TEST_ASSERT_EQUAL_STRING(std::string(want).c_str(), std::string(got).c_str())

#define RTY_TESTS(...)                                       \
    void setUp(void) {}                                      \
    void tearDown(void) {}                                   \
    int main(int argc, char** argv) {                        \
        if (UnityParseOptions(argc, argv) != 0) return 2;    \
        UNITY_BEGIN();                                       \
        __VA_ARGS__                                          \
        return UNITY_END();                                  \
    }
