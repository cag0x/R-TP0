#pragma once
// Audio the speech detector takes for talk, made here: the tests need no recording.
#include <cmath>
#include <cstdint>
#include <vector>

// 1 s of near silence, 1 s of syllables, 2 s of near silence: one clip.
inline std::vector<float> talk() {
    std::vector<float> s(16000 * 4);
    uint32_t seed = 1;
    for (size_t i = 0; i < s.size(); ++i) {
        seed = seed * 1664525 + 1013904223;
        s[i] = 0.0005f * ((seed >> 8) / 8388608.0f - 1);
        if (i >= 16000 && i < 32000 && i % 4000 < 2400) s[i] += 0.2f * (float)std::sin(0.3927 * (double)i);
    }
    return s;
}
