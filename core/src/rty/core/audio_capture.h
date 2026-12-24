#pragma once
/// @file
/// Audio devices, and recording one as engines take it: 16 kHz mono.
#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace rty::audio {

/// @addtogroup core_audio
/// @{

/// The Windows audio driver a device is opened through.
enum class Driver {
    Wasapi,       ///< WASAPI: outputs (as loopback) and inputs
    DirectSound,  ///< DirectSound: inputs only
    Mme,          ///< MME (WinMM): inputs only; Windows cuts their names to 31 characters
};
/// A driver's name, as the Input page shows it.
/// @param driver The driver.
/// @return "WASAPI", "DirectSound" or "MME".
const char* driver_name(Driver driver);

/// An audio device: an output, recorded as what it plays (WASAPI loopback), or an input such as a microphone.
struct Device {
    std::string name;                ///< its name, as Windows shows it
    bool output = true;              ///< an output (recorded as loopback), or an input
    Driver driver = Driver::Wasapi;  ///< the driver it's opened through
    bool is_default = false;         ///< Windows' default device of its kind, as the driver reports it
};
/// Every audio device, grouped by driver: WASAPI outputs and inputs, then DirectSound and MME inputs.
/// @param why Why some or all can't be listed, when they can't.
/// @return The devices, in that order.
std::vector<Device> list_devices(std::string& why);
/// Makes every list_devices(), and opening and closing a device, take this much longer, as with a slow Windows audio
/// service (the developer flag `--slow-devices`).
/// @param ms How much longer, in ms.
void slow_devices_for_test(int ms);

/// Records a device as 16 kHz mono samples (through miniaudio).
class Capture {
public:
    static constexpr unsigned MAX_SECONDS = 60;  ///< older audio is dropped if nobody takes it
    /// Gets the audio as it arrives, on the capture's own thread (MMCSS "Pro Audio" with WASAPI): samples, count. It
    /// must be quick: the device waits for it.
    using Sink = std::function<void(const float*, size_t)>;

    /// A capture that isn't recording.
    Capture();
    /// Stops recording.
    ~Capture();
    Capture(const Capture&) = delete;             ///< captures don't copy
    Capture& operator=(const Capture&) = delete;  ///< captures don't copy

    /// Records the system's default output.
    /// @param why Why it can't start, when it can't.
    /// @return True if it's recording.
    bool start_loopback(std::string& why) { return start(nullptr, why); }
    /// Records a device, stopping any recording first.
    /// @param device The device; nullptr: the default output.
    /// @param why Why it can't start, when it can't.
    /// @param sink If set, gets the audio as it arrives, instead of take().
    /// @return True if it's recording.
    bool start(const Device* device, std::string& why, Sink sink = {});
    /// Stops recording; samples not taken yet are dropped.
    void stop();
    /// Whether it's recording.
    /// @return True between a successful start() and stop(), even if the device was lost since (see lost()).
    bool running() const;
    /// Started, but the device stopped by itself: unplugged, disabled, or Windows invalidated it. start() again to
    /// reconnect.
    /// @return True if the device was lost.
    bool lost() const;
    /// Stops the device as a disconnect would (IPC `live lose`).
    void lose_for_test();
    /// The device being recorded.
    /// @return Its name.
    std::string device_name() const;
    /// The samples recorded since the last take.
    /// @param arrived When the oldest of them arrived (steady clock), if not null and there are any.
    /// @return Them, oldest first.
    std::vector<float> take(std::chrono::steady_clock::time_point* arrived = nullptr);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;  ///< the miniaudio device; on the heap, so it never moves
};

/// @}

}  // namespace rty::audio
