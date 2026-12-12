/// @file
/// Implementation of rty/core/audio_play.h.
/// @ingroup core_audio
#include "rty/core/audio_play.h"
#include <mutex>
#include "miniaudio.h"

namespace rty::audio {

static std::mutex g_mutex;        ///< guards everything below
static ma_engine g_engine;        ///< miniaudio's engine on the default output, made on the first play
static ma_sound g_sound;          ///< the file playing
static bool g_engine_ok = false;  ///< g_engine is made
static bool g_sound_ok = false;   ///< g_sound is loaded

/// Stops and frees g_sound; g_mutex must be held.
static void stop_locked() {
    if (!g_sound_ok) return;
    ma_sound_uninit(&g_sound);
    g_sound_ok = false;
}

bool play_file(const std::wstring& path, std::string& why) {
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_engine_ok) {
        ma_result r = ma_engine_init(nullptr, &g_engine);  // lives until the process ends
        if (r != MA_SUCCESS) return why = std::string("can't open the output: ") + ma_result_description(r), false;
        g_engine_ok = true;
    }
    stop_locked();
    ma_result r = ma_sound_init_from_file_w(&g_engine, path.c_str(), MA_SOUND_FLAG_DECODE, nullptr, nullptr, &g_sound);
    if (r != MA_SUCCESS) return why = std::string("can't play it: ") + ma_result_description(r), false;
    g_sound_ok = true;
    ma_sound_start(&g_sound);
    return true;
}

bool playing() {
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_sound_ok && !ma_sound_at_end(&g_sound);
}

void stop_playing() {
    std::lock_guard<std::mutex> lock(g_mutex);
    stop_locked();
}

}  // namespace rty::audio
