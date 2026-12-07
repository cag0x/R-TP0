// Unit test for decoding audio files to 16 kHz mono: writes WAV files and reads them back.
#include "core/audio_file.h"
#include <cmath>
#include <cstdint>
#include <cstdio>

static int g_fail = 0;
static void check(const char* name, bool ok) {
    std::printf("%s: %s\n", ok ? "pass" : "FAIL", name);
    if (!ok) g_fail = 1;
}

// One second of a 440 Hz tone as 16-bit PCM WAV.
static void write_wav(const char* path, uint32_t rate, uint16_t channels) {
    FILE* f = fopen(path, "wb");
    uint32_t data = rate * channels * 2;
    auto u16 = [&](uint32_t v) { fputc(v & 255, f), fputc(v >> 8 & 255, f); };
    auto u32 = [&](uint32_t v) { u16(v & 0xFFFF), u16(v >> 16); };
    fputs("RIFF", f), u32(36 + data), fputs("WAVEfmt ", f), u32(16), u16(1), u16(channels), u32(rate);
    u32(rate * channels * 2), u16(channels * 2), u16(16), fputs("data", f), u32(data);
    for (uint32_t i = 0; i < rate; ++i)
        for (int c = 0; c < channels; ++c) u16((uint16_t)(int16_t)(16000 * std::sin(2 * 3.14159265 * 440 * i / rate)));
    fclose(f);
}

int main() {
    std::vector<float> s;
    std::string why;
    write_wav("test_audio.tmp.wav", 16000, 1);
    check("16 kHz mono: one second", rty::audio::read_file(L"test_audio.tmp.wav", s, why) && s.size() == 16000);
    float peak = 0;
    for (float v : s) peak = std::fmax(peak, std::fabs(v));
    check("samples scaled to -1..1", peak > 0.45f && peak < 0.5f);
    write_wav("test_audio.tmp.wav", 44100, 2);
    check("44.1 kHz stereo resampled to one second at 16 kHz",
          rty::audio::read_file(L"test_audio.tmp.wav", s, why) && s.size() > 15900 && s.size() <= 16000);
    FILE* f = fopen("test_audio.tmp.wav", "wb");
    fputs("hello, not audio at all", f);
    fclose(f);
    check("refuses non-audio", !rty::audio::read_file(L"test_audio.tmp.wav", s, why) && !why.empty());
    check("missing file", !rty::audio::read_file(L"no-such-file.wav", s, why));
    std::remove("test_audio.tmp.wav");
    return g_fail;
}
