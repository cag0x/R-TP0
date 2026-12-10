#pragma once
/// @file
/// Playing an audio file, for the sample talk.
#include <string>

namespace rty::audio {

/// @addtogroup core_audio
/// @{

/// Plays an audio file on the default output device (miniaudio's engine), replacing anything playing. Used for
/// the sample talk: the loopback capture hears it like any other sound.
/// @param path The file: anything miniaudio decodes (WAV, MP3, FLAC).
/// @param why Why it can't be played, when it can't.
/// @return True if it started playing.
bool play_file(const std::wstring& path, std::string& why);
/// Whether play_file()'s file is still playing.
/// @return True until it ends or stop_playing().
bool playing();
/// Stops play_file()'s file, if it's playing.
void stop_playing();

/// @}

}  // namespace rty::audio
