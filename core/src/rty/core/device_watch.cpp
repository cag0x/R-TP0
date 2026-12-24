/// @file
/// Implementation of rty/core/device_watch.h.
/// @ingroup core_audio
#include "rty/core/device_watch.h"
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <utility>

namespace rty::audio {

/// What the watch and its thread share.
struct DeviceWatch::State {
    std::function<void()> listed;   ///< called after each listing, with mutex held
    List list;                      ///< lists the devices
    std::mutex mutex;               ///< guards what follows
    std::condition_variable wake;   ///< a new listing, or quit
    std::optional<Listing> newest;  ///< not taken yet
    bool quit = false;              ///< the watch is gone
};

DeviceWatch::DeviceWatch(std::function<void()> listed, List list, int every_ms) : state_(std::make_shared<State>()) {
    state_->listed = std::move(listed);
    state_->list = std::move(list);
    std::thread([state = state_, every_ms] {
        for (;;) {
            Listing now;
            now.devices = state->list(now.why);
            std::unique_lock<std::mutex> lock(state->mutex);
            if (state->quit) break;
            state->newest = std::move(now);
            state->listed();
            state->wake.notify_all();
            if (state->wake.wait_for(lock, std::chrono::milliseconds(every_ms), [&] { return state->quit; })) break;
        }
    }).detach();
}

DeviceWatch::~DeviceWatch() {
    std::lock_guard<std::mutex> lock(state_->mutex);
    state_->quit = true;
    state_->wake.notify_all();
}

std::optional<DeviceWatch::Listing> DeviceWatch::take(int wait_ms) {
    std::unique_lock<std::mutex> lock(state_->mutex);
    state_->wake.wait_for(lock, std::chrono::milliseconds(wait_ms), [&] { return state_->newest.has_value(); });
    return std::exchange(state_->newest, std::nullopt);
}

}  // namespace rty::audio
