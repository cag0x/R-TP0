#pragma once
/// @file
/// Keeps what plugins plot (issue #22): a Store for each curve, filled from the audio thread without ever waiting, and
/// Stores, which holds them all under one memory limit. No Win32.
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>
#include "rty/graphs/view.h"

namespace rty::graphs {

/// @addtogroup graphs
/// @{

struct Page;  // store.cpp
class Store;

/// All stores together: how long their values stay, and the memory they may use. Outlives its stores.
/// Any thread but the audio thread; drain() comes from one thread about 30 times a second.
class Stores {
public:
    static constexpr uint64_t DEFAULT_LIMIT = 500 << 20;  ///< bytes for all stores, until limit() says otherwise
    static constexpr uint64_t MIN_LIMIT = 20 << 20;       ///< the least limit() takes, in bytes

    /// No stores yet.
    /// @param free_bytes Returns the bytes the PC still has: free memory, or what Windows can still commit if that is
    /// less. Asked at each drain() and before each growth.
    explicit Stores(std::function<uint64_t()> free_bytes);
    ~Stores();
    Stores(const Stores&) = delete;             ///< stores point to it
    Stores& operator=(const Stores&) = delete;  ///< stores point to it

    /// Makes an empty store, its ring touched, so that the audio thread's first call doesn't wait for Windows.
    /// @return The store, or null if the limit or the PC's memory has no room for its ring.
    std::unique_ptr<Store> add();
    /// Moves what the audio threads sent into the stores, and drops what is too old or over the limit.
    void drain();
    /// Sets how long values stay. Shorter drops the oldest at once.
    /// @param seconds From the newest value of all stores back, 5 to 3600 (else the nearest of them); 300 at first.
    void keep(double seconds);
    /// Sets the memory for all stores. Less drops the oldest at once. Whatever is asked, it never gets more than half
    /// of what the PC would have free without the stores, and that is checked again as they grow.
    /// @param bytes The memory; below MIN_LIMIT it becomes MIN_LIMIT.
    /// @return The limit now, in bytes.
    uint64_t limit(uint64_t bytes);
    /// The memory in use.
    /// @return Bytes, rings included.
    uint64_t used() const;
    /// How long values really stay.
    /// @return keep()'s seconds, or fewer if the memory doesn't hold that many.
    double fits() const;

private:
    friend class Store;
    /// The limit now, by the PC's free memory.
    /// @return Bytes.
    uint64_t allowed() const;
    /// Takes the page that ended first out of its store, and cuts all stores at its end.
    /// @return The page, or null if no store has one.
    Page* take_oldest();
    /// Finds a page to fill: a new one, or the oldest at the limit or if Windows has no memory.
    /// @return The page, empty, or null if there isn't even an old one.
    Page* new_page();
    /// Frees the oldest pages until there is room.
    /// @param room Bytes that must fit under the limit.
    /// @return False if they don't, with no page left.
    bool shrink(uint64_t room);
    /// Keeps a block of values.
    /// @param s Its store.
    /// @param t The first value's time.
    /// @param dt The time between two values.
    /// @param v The values.
    /// @param n How many.
    void append(Store& s, double t, float dt, const float* v, uint32_t n);

    mutable std::mutex mutex_;  ///< guards all below and each store's pages; the audio thread never takes it
    std::function<uint64_t()> free_bytes_;  ///< the PC's free memory
    std::vector<Store*> stores_;            ///< all of them
    uint64_t wanted_ = DEFAULT_LIMIT;       ///< the limit asked for
    uint64_t used_ = 0;                     ///< bytes in use
    double keep_ = 300;                     ///< seconds values stay
    double newest_ = 0;                     ///< the newest value's time in all stores
    double cut_ = -1e300;                   ///< before this time, values went for lack of memory; no store shows them
};

/// What one curve was sent. plot() is for the audio thread, the rest for any other.
class Store {
public:
    /// Drops its values. No plot() may be running or come after.
    ~Store();
    Store(const Store&) = delete;             ///< its ring has one writer
    Store& operator=(const Store&) = delete;  ///< its ring has one writer

    /// Adds a block of values. Never waits, allocates or locks. A NaN is kept and interrupts the line.
    /// Refused, and counted in refused(): a time that isn't after the last value's, more than a second of values or
    /// more than 32768, and a call while another thread is in plot(). With the ring full (2 s at 16 kHz) the block is
    /// lost: see lost().
    /// @param t The first value's time, seconds of the stream.
    /// @param values The values, raw; copied.
    /// @param count How many.
    /// @param rate Values per second.
    void plot(double t, const float* values, size_t count, double rate);
    /// Adds one value, as above.
    /// @param t Its time, seconds of the stream.
    /// @param value The value, raw.
    void plot(double t, float value) { plot(t, &value, 1, 1); }
    /// Shows or hides the curve. Hidden, plot() returns at once; what was sent before stays until it's too old.
    /// @param on True: shown, as at first.
    void show(bool on) { shown_.store(on, std::memory_order_relaxed); }

    /// What lies between two times, for a picture: a point per column at most, plus one before and one after. A gap is
    /// where values were lost, or where nothing came for over 0.1 s and over 5 times the usual distance; gaps within
    /// one column are put together.
    /// @param from The picture's left edge, seconds of the stream.
    /// @param to Its right edge.
    /// @param columns Its width in pixels.
    /// @param out Gets the points and gaps; reuse it, so nothing is allocated for each picture.
    void read(double from, double to, int columns, View& out) const;
    /// Values lost because the ring was full or the memory had no room; drawn as a gap.
    /// @return How many since the start.
    uint64_t lost() const { return lost_.load(std::memory_order_relaxed); }
    /// Values refused because of how plot() was called.
    /// @return How many since the start.
    uint64_t refused() const { return refused_.load(std::memory_order_relaxed); }

private:
    friend class Stores;
    /// What plot() puts in the ring beside the values.
    struct Block {
        double t;        ///< the first value's time
        float dt;        ///< the time between two; 0: a single value
        uint32_t count;  ///< how many values
        uint32_t lost;   ///< values lost since the block before
    };
    static constexpr uint32_t VALUES = 32768;  ///< the ring's room for values; a power of two, as the counters wrap
    static constexpr uint32_t BLOCKS = 8192;   ///< its room for blocks; a power of two

    /// An empty store.
    /// @param all Where it belongs.
    explicit Store(Stores& all) : all_(all) {}

    // plot()'s, under busy_. Each group has cache lines of its own, so the threads don't slow each other down.
    alignas(64) std::atomic<bool> busy_{false};  ///< a thread is in plot()
    double last_ = -1e300;                       ///< the last value's time
    uint32_t values_head_ = 0;                   ///< values put into the ring
    uint32_t losing_ = 0;                        ///< values lost since the last block in the ring
    std::atomic<uint32_t> head_{0};              ///< blocks put into the ring
    // drain()'s, under the stores' mutex.
    alignas(64) std::atomic<uint32_t> tail_{0};  ///< blocks taken out
    std::atomic<uint32_t> values_tail_{0};       ///< values taken out
    Page* first_ = nullptr;                      ///< the oldest page
    Page* last_page_ = nullptr;                  ///< the page being filled
    double end_ = 0;                             ///< the last value kept: its time
    double spacing_ = 0;                         ///< the time between it and the one before
    bool any_ = false;                           ///< there was one
    uint64_t missing_ = 0;                       ///< values lost since then
    // Both.
    alignas(64) std::atomic<bool> shown_{true};  ///< plot() keeps values
    std::atomic<uint64_t> lost_{0};              ///< see lost()
    std::atomic<uint64_t> refused_{0};           ///< see refused()
    Stores& all_;                                ///< where it belongs
    Block blocks_[BLOCKS] = {};                  ///< the ring's blocks
    float values_[VALUES] = {};                  ///< the ring's values
};

/// @}

}  // namespace rty::graphs
