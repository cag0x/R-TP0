#pragma once
/// @file
/// Opens and closes an audio device on a thread of its own: Windows' audio service may answer late or never, and
/// nobody has to wait for it (issue #178).
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include "rty/core/audio_capture.h"

namespace rty::audio {

/// @addtogroup core_audio
/// @{

/// Records the device last asked for. Its thread opens and closes it, one at a time, skips wishes made meanwhile, and
/// opens it again when it fails or is lost (every 500 ms). Only the newest wish's sink gets audio.
class CaptureWorker {
public:
    /// What the thread does with the device; tests give a fake one.
    struct Device {
        /// Opens the device and calls the sink with its audio. dev: nullptr for the default output.
        std::function<bool(const audio::Device* dev, std::string& why, Capture::Sink sink)> open;
        std::function<void()> close;        ///< closes it; nothing if it isn't open
        std::function<bool()> lost;         ///< whether it stopped by itself since it opened
        std::function<void()> lose;         ///< stops it as a disconnect would (IPC `live lose`)
        std::function<std::string()> name;  ///< its name
    };
    /// What the thread did with the newest wish.
    struct State {
        unsigned long long wish = 0;  ///< the wish it's about, as want() returned it
        bool recording = false;       ///< the device is open and records
        int losses = 0;               ///< how often it stopped by itself while recording (then it's opened again)
        std::string why;              ///< why it couldn't be opened the last time it was tried; "" if it could
        std::string name;             ///< the device's name, while it records
        int opening_ms = 0;           ///< how long an open under way takes so far; 0: none under way
    };

    /// A worker with a real device (Capture), recording nothing.
    CaptureWorker();
    /// A worker with this device.
    /// @param device What its thread does.
    explicit CaptureWorker(Device device);
    /// Closes the device without waiting: the thread does it, then ends. The sinks aren't called any more.
    ~CaptureWorker();
    CaptureWorker(const CaptureWorker&) = delete;             ///< workers don't copy
    CaptureWorker& operator=(const CaptureWorker&) = delete;  ///< workers don't copy

    /// Asks for a device to be recorded, instead of any other. Returns at once.
    /// @param device The device; nullptr: the default output.
    /// @param sink Gets its audio, on the device's thread, until the next wish.
    /// @return The wish's number, for state().
    unsigned long long want(const audio::Device* device, Capture::Sink sink);
    /// Asks for nothing to be recorded. Returns at once; the sink isn't called any more from now on.
    void want_none();
    /// How the newest wish goes.
    /// @return It.
    State state() const;
    /// As if the device was unplugged (IPC `live lose`).
    void lose_for_test();
    /// Whether every worker has its device closed and nothing under way: at quit, else the app is ended (main.cpp).
    /// @return True if so.
    static bool all_idle();

private:
    struct Shared;
    std::shared_ptr<Shared> shared_;  ///< shared with the thread, which may outlive the worker
};

/// @}

}  // namespace rty::audio
