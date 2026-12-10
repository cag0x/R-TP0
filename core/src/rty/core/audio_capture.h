#pragma once
#include <memory>
#include <string>
#include <vector>

namespace rty::audio {

// An audio device: an output, recorded as what it plays (WASAPI loopback), or an input such as a microphone.
struct Device {
    std::string name;
    bool output = true;
};
std::vector<Device> list_devices(std::string& why);  // outputs first

// Records a device as 16 kHz mono samples (through miniaudio).
class Capture {
public:
    static constexpr unsigned MAX_SECONDS = 60;  // older audio is dropped if nobody takes it

    Capture();
    ~Capture();
    Capture(const Capture&) = delete;
    Capture& operator=(const Capture&) = delete;

    bool start_loopback(std::string& why) { return start(nullptr, why); }  // the system's default output
    bool start(const Device* device, std::string& why);                    // nullptr: the default output
    void stop();
    bool running() const;
    // Started, but the device stopped by itself: unplugged, disabled, or Windows invalidated it. start() again to
    // reconnect.
    bool lost() const;
    void lose_for_test();  // stops the device as a disconnect would (IPC `live lose`)
    std::string device_name() const;
    std::vector<float> take();  // everything recorded since the last take, oldest first

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace rty::audio
