// Unit test for decoding audio files to 16 kHz mono: writes WAV files and reads them back.
#define _USE_MATH_DEFINES  // M_PI, for MSVC too
#include "rty/core/audio_file.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include "rty_test.h"

// One second of a 440 Hz tone as 16-bit PCM WAV. Each test uses its own file: ctest may run them at once.
static void write_wav(const char* path, uint32_t rate, uint16_t channels) {
    FILE* f = fopen(path, "wb");
    uint32_t data = rate * channels * 2;
    auto u16 = [&](uint32_t v) { fputc(v & 255, f), fputc(v >> 8 & 255, f); };
    auto u32 = [&](uint32_t v) { u16(v & 0xFFFF), u16(v >> 16); };
    fputs("RIFF", f), u32(36 + data), fputs("WAVEfmt ", f), u32(16), u16(1), u16(channels), u32(rate);
    u32(rate * channels * 2), u16(channels * 2), u16(16), fputs("data", f), u32(data);
    for (uint32_t i = 0; i < rate; ++i)
        for (int c = 0; c < channels; ++c) u16((uint16_t)(int16_t)(16000 * std::sin(2 * M_PI * 440 * i / rate)));
    fclose(f);
}

static void test_mono_16k_one_second() {
    std::vector<float> s;
    std::string why;
    write_wav("test_audio_mono.tmp.wav", 16000, 1);
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::read_file(L"test_audio_mono.tmp.wav", s, why), why.c_str());
    TEST_ASSERT_EQUAL(16000, s.size());
    float peak = 0;
    for (float v : s) peak = std::fmax(peak, std::fabs(v));
    TEST_ASSERT_FLOAT_WITHIN(0.03f, 0.4883f, peak);  // 16000 / 32768: scaled to -1..1
    std::remove("test_audio_mono.tmp.wav");
}
static void test_stereo_44k_resampled() {
    std::vector<float> s;
    std::string why;
    write_wav("test_audio_stereo.tmp.wav", 44100, 2);
    TEST_ASSERT_TRUE_MESSAGE(rty::audio::read_file(L"test_audio_stereo.tmp.wav", s, why), why.c_str());
    TEST_ASSERT_UINT_WITHIN(100, 15950, s.size());  // one second at 16 kHz, give or take the resampler's edge
    TEST_ASSERT_LESS_OR_EQUAL(16000, s.size());
    std::remove("test_audio_stereo.tmp.wav");
}
static void test_refuses_non_audio() {
    std::vector<float> s;
    std::string why;
    FILE* f = fopen("test_audio_bad.tmp.wav", "wb");
    fputs("hello, not audio at all", f);
    fclose(f);
    TEST_ASSERT_FALSE(rty::audio::read_file(L"test_audio_bad.tmp.wav", s, why));
    TEST_ASSERT_FALSE(why.empty());
    std::remove("test_audio_bad.tmp.wav");
}
static void test_missing_file() {
    std::vector<float> s;
    std::string why;
    TEST_ASSERT_FALSE(rty::audio::read_file(L"no-such-file.wav", s, why));
}

RTY_TESTS(RUN_TEST(test_mono_16k_one_second); RUN_TEST(test_stereo_44k_resampled); RUN_TEST(test_refuses_non_audio);
          RUN_TEST(test_missing_file);)
