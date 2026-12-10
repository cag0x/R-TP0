/// @file
/// Implementation of rty/core/audio_file.h.
/// @ingroup core_audio
#include "rty/core/audio_file.h"
#include "miniaudio.h"

namespace rty::audio {

bool read_file(const std::wstring& path, std::vector<float>& samples, std::string& why) {
    ma_decoder_config config = ma_decoder_config_init(ma_format_f32, 1, SAMPLE_RATE);
    ma_decoder decoder;
    ma_result r = ma_decoder_init_file_w(path.c_str(), &config, &decoder);
    if (r != MA_SUCCESS) return why = std::string("can't decode it: ") + ma_result_description(r), false;
    samples.clear();
    float chunk[4096];
    ma_uint64 got = 0;
    while (ma_decoder_read_pcm_frames(&decoder, chunk, std::size(chunk), &got) == MA_SUCCESS && got > 0)
        samples.insert(samples.end(), chunk, chunk + got);
    ma_decoder_uninit(&decoder);
    if (samples.empty()) return why = "no audio in it", false;
    return true;
}

bool write_wav(const std::wstring& path, const std::vector<float>& samples, std::string& why) {
    ma_encoder_config config = ma_encoder_config_init(ma_encoding_format_wav, ma_format_f32, 1, SAMPLE_RATE);
    ma_encoder encoder;
    ma_result r = ma_encoder_init_file_w(path.c_str(), &config, &encoder);
    if (r != MA_SUCCESS) return why = std::string("can't write it: ") + ma_result_description(r), false;
    r = ma_encoder_write_pcm_frames(&encoder, samples.data(), samples.size(), nullptr);
    ma_encoder_uninit(&encoder);
    if (r != MA_SUCCESS) return why = std::string("can't write it: ") + ma_result_description(r), false;
    return true;
}

}  // namespace rty::audio
