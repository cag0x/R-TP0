#pragma once
#include <memory>
#include <string>
#include <vector>

namespace rty::audio {

// Records what the default playback device plays (WASAPI loopback, through miniaudio), as 16 kHz mono samples.
class Capture {
public:
    static constexpr unsigned MAX_SECONDS = 60;  // older audio is dropped if nobody takes it

    Capture();
    ~Capture();
    Capture(const Capture&) = delete;
    Capture& operator=(const Capture&) = delete;

    bool start_loopback(std::string& why);  // the system's default output device
    void stop();
    bool running() const;
    std::string device_name() const;
    std::vector<float> take();  // everything recorded since the last take, oldest first

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace rty::audio
