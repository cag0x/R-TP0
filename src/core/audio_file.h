#pragma once
#include <string>
#include <vector>

namespace rty::audio {

constexpr unsigned SAMPLE_RATE = 16000;  // what engines take

// Decodes an audio file (WAV, MP3 or FLAC, with miniaudio) to 16 kHz mono samples in -1..1, resampling and mixing
// down as needed. On failure `why` says what went wrong.
bool read_file(const std::wstring& path, std::vector<float>& samples, std::string& why);

// Writes 16 kHz mono samples as a 32-bit float WAV file (miniaudio's encoder).
bool write_wav(const std::wstring& path, const std::vector<float>& samples, std::string& why);

}  // namespace rty::audio
