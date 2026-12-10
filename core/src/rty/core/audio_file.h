#pragma once
/// @file
/// Reading audio files as engines take them, and writing clips as WAV.
#include <string>
#include <vector>

namespace rty::audio {

/// @addtogroup core_audio
/// @{

constexpr unsigned SAMPLE_RATE = 16000;  ///< what engines take

/// Decodes an audio file (WAV, MP3 or FLAC, with miniaudio) to 16 kHz mono samples in -1..1, resampling and mixing
/// down as needed.
/// @param path The file.
/// @param samples Gets the samples.
/// @param why What went wrong, on failure.
/// @return True if it was read.
bool read_file(const std::wstring& path, std::vector<float>& samples, std::string& why);

/// Writes 16 kHz mono samples as a 32-bit float WAV file (miniaudio's encoder).
/// @param path The file; replaced if it exists.
/// @param samples The samples.
/// @param why What went wrong, on failure.
/// @return True if it was written.
bool write_wav(const std::wstring& path, const std::vector<float>& samples, std::string& why);

/// @}

}  // namespace rty::audio
