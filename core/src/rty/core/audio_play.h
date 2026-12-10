#pragma once
#include <string>

namespace rty::audio {

// Plays an audio file on the default output device (miniaudio's engine), replacing anything playing. Used for
// the sample talk: the loopback capture hears it like any other sound.
bool play_file(const std::wstring& path, std::string& why);
bool playing();
void stop_playing();

}  // namespace rty::audio
