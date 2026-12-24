/// @file
/// Implementation of rty/core/capture_worker.h.
/// @ingroup core_audio
#include "rty/core/capture_worker.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <utility>

namespace rty::audio {

namespace {
std::atomic<int> s_busy{0};               ///< workers with a device open or a wish not carried out yet
using Clock = std::chrono::steady_clock;  ///< for how long an open takes
}  // namespace

/// What the worker and its thread share.
struct CaptureWorker::Shared {
    Device device;  ///< used on the thread only

    std::mutex mutex;                     ///< guards what follows
    std::condition_variable wake;         ///< a new wish, lose_for_test(), or quit
    unsigned long long wish = 0;          ///< counts the wishes
    bool on = false;                      ///< the newest wish is to record
    std::optional<audio::Device> wanted;  ///< what; nothing: the default output
    Capture::Sink sink;                   ///< for the newest wish
    bool lose = false;                    ///< lose_for_test() asked
    bool quit = false;                    ///< the worker is gone
    bool busy = false;                    ///< counted in s_busy
    State state;                          ///< what the thread did
    Clock::time_point opening;            ///< when the open under way began; {} if none

    std::mutex sink_mutex;             ///< held while a sink runs, and while the wish changes
    unsigned long long sink_wish = 0;  ///< only this wish's sink gets audio

    /// Counts the worker as busy or not.
    /// @param now Busy now. Called with mutex held.
    void set_busy(bool now) {
        if (now != busy) s_busy += now ? 1 : -1;
        busy = now;
    }
    /// A new wish: from now on the sink of no other is called.
    /// @param record To record.
    /// @param dev What, if to record; nullptr: the default output.
    /// @param s The sink, if to record.
    /// @return Its number.
    unsigned long long change(bool record, const audio::Device* dev, Capture::Sink s) {
        std::lock_guard<std::mutex> sink_lock(sink_mutex);
        std::lock_guard<std::mutex> lock(mutex);
        sink_wish = ++wish;
        on = record;
        wanted = dev ? std::optional<audio::Device>(*dev) : std::nullopt;
        sink = std::move(s);
        set_busy(true);
        wake.notify_all();
        return wish;
    }
    /// The thread: carries out the newest wish, and opens a failed or lost device again.
    /// @param self Itself, kept alive until the thread ends.
    static void run(std::shared_ptr<Shared> self);
};

void CaptureWorker::Shared::run(std::shared_ptr<Shared> self) {
    Shared& s = *self;
    unsigned long long done = 0;  // the wish being carried out
    bool open = false;
    Clock::time_point retry;  // when to open again after a failure or a loss
    std::unique_lock<std::mutex> lock(s.mutex);
    // Opens what the wish asks for, with the lock released meanwhile. Called with it held.
    auto try_open = [&] {
        std::optional<audio::Device> dev = s.wanted;
        unsigned long long wish = done;
        Shared* shared = &s;
        // Called on the device's thread: only while this wish is the newest one.
        auto guarded = [shared, wish, sink = s.sink](const float* samples, size_t count) {
            std::lock_guard<std::mutex> sink_lock(shared->sink_mutex);
            if (shared->sink_wish == wish) sink(samples, count);
        };
        s.opening = Clock::now();
        lock.unlock();
        if (open) s.device.close();
        std::string why;
        open = s.device.open(dev ? &*dev : nullptr, why, guarded);
        std::string name = open ? s.device.name() : "";
        lock.lock();
        s.opening = {};
        retry = Clock::now() + std::chrono::milliseconds(500);
        if (s.wish != done) return;  // a new wish came meanwhile: the next turn carries it out
        s.state.recording = open;
        s.state.why = why;
        s.state.name = name;
    };
    for (;;) {
        if (s.quit || s.wish != done) {
            if (open) {
                lock.unlock();
                s.device.close();
                lock.lock();
                open = false;
            }
            if (s.quit) {
                s.set_busy(false);
                return;
            }
            done = s.wish;
            s.state = State{done};
            if (s.on) try_open();
            s.set_busy(open || s.wish != done);
            continue;
        }
        if (s.lose) {
            s.lose = false;
            lock.unlock();
            if (open) s.device.lose();
            lock.lock();
        }
        if (s.on && open) {
            lock.unlock();
            bool lost = s.device.lost();
            lock.lock();
            if (lost && s.wish == done) {
                s.state.recording = false;
                ++s.state.losses;
                s.state.name.clear();
                retry = Clock::now();  // at once, then every 500 ms
            }
            if (!lost) retry = Clock::time_point::max();
        }
        if (s.on && s.wish == done && !s.quit && Clock::now() >= retry) {
            try_open();  // failed or lost: again, as the same wish, so that its sink gets the audio
            continue;
        }
        s.wake.wait_for(lock, std::chrono::milliseconds(s.on && !open ? 50 : 500),
                        [&] { return s.quit || s.wish != done || s.lose; });
    }
}

/// The real device: a Capture.
/// @return What CaptureWorker's thread does with it.
static CaptureWorker::Device real_device() {
    auto capture = std::make_shared<Capture>();
    return CaptureWorker::Device{
        [capture](const audio::Device* dev, std::string& why, Capture::Sink sink) {
            return capture->start(dev, why, std::move(sink));
        },
        [capture] { capture->stop(); },
        [capture] { return capture->lost(); },
        [capture] { capture->lose_for_test(); },
        [capture] { return capture->device_name(); },
    };
}

CaptureWorker::CaptureWorker() : CaptureWorker(real_device()) {}

CaptureWorker::CaptureWorker(Device device) : shared_(std::make_shared<Shared>()) {
    shared_->device = std::move(device);
    std::thread(Shared::run, shared_).detach();
}

CaptureWorker::~CaptureWorker() {
    std::lock_guard<std::mutex> sink_lock(shared_->sink_mutex);
    std::lock_guard<std::mutex> lock(shared_->mutex);
    shared_->sink_wish = 0;
    shared_->quit = true;
    shared_->set_busy(true);  // until the thread has closed the device
    shared_->wake.notify_all();
}

unsigned long long CaptureWorker::want(const audio::Device* device, Capture::Sink sink) {
    return shared_->change(true, device, std::move(sink));
}

void CaptureWorker::want_none() { shared_->change(false, nullptr, {}); }

CaptureWorker::State CaptureWorker::state() const {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    State out = shared_->state;
    out.wish = shared_->wish;
    if (shared_->state.wish != shared_->wish) out = State{shared_->wish};  // not begun yet
    if (shared_->opening != Clock::time_point{})
        out.opening_ms = std::max(
            1, (int)std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - shared_->opening).count());
    return out;
}

void CaptureWorker::lose_for_test() {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    shared_->lose = true;
    shared_->wake.notify_all();
}

bool CaptureWorker::all_idle() { return s_busy == 0; }

}  // namespace rty::audio
