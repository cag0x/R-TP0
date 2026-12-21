#pragma once
/// @file
/// Keeps the list of audio devices current on a thread of its own: Windows' audio service may answer late or never,
/// and nobody has to wait for it (issue #178).
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "rty/core/audio_capture.h"

namespace rty::audio {

/// @addtogroup core_audio
/// @{

/// Lists the audio devices again and again, one listing at a time. COM must be initialized in the process,
/// multithreaded. shortcut: polls (~1 ms a listing); IMMNotificationClient would be instant, if a second is too slow.
class DeviceWatch {
public:
    /// One listing.
    struct Listing {
        std::vector<Device> devices;  ///< the devices
        std::string why;              ///< why some or all can't be listed, when they can't
    };
    /// Lists the devices, as list_devices() does.
    using List = std::function<std::vector<Device>(std::string& why)>;

    /// Starts the first listing.
    /// @param listed Called on the watch's thread after each listing: take() has it now. It must be quick, and it
    /// isn't called any more once the watch is destroyed.
    /// @param list Lists the devices.
    /// @param every_ms The pause between two listings.
    explicit DeviceWatch(std::function<void()> listed, List list = list_devices, int every_ms = 1000);
    /// Ends the watch without waiting for a listing under way: its thread ends after it, or with the process.
    ~DeviceWatch();
    DeviceWatch(const DeviceWatch&) = delete;             ///< watches don't copy
    DeviceWatch& operator=(const DeviceWatch&) = delete;  ///< watches don't copy

    /// The newest listing.
    /// @param wait_ms How long to wait for one, at most.
    /// @return It, once; nothing if there's none since the last take().
    std::optional<Listing> take(int wait_ms = 0);

private:
    struct State;
    std::shared_ptr<State> state_;  ///< shared with the thread, which may outlive the watch
};

/// @}

}  // namespace rty::audio
