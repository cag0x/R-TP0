#pragma once
/// @file
/// Model downloads: HTTPS through libcurl over several connections at once (with Windows' Schannel and proxy setting),
/// SHA-256 through CNG.
#include <atomic>
#include <chrono>
#include <cstdint>
#include <deque>
#include <utility>
#include <functional>
#include <string>

namespace rty::download {

/// @addtogroup core_system
/// @{

/// SHA-256 of bytes fed in pieces.
class Sha256 {
public:
    /// Starts a hash.
    Sha256();
    ~Sha256();
    /// Feeds the next piece.
    /// @param data The bytes.
    /// @param size How many.
    void add(const void* data, size_t size);
    /// Ends the hash.
    /// @return The SHA-256 of everything fed in, lowercase hex.
    std::string hex();

private:
    void* alg_ = nullptr;   ///< CNG's SHA-256 algorithm handle
    void* hash_ = nullptr;  ///< CNG's hash handle
};

/// Fetches url into dest: written to dest + ".part", checked against sha256 (lowercase hex), then renamed, so dest is
/// only ever a whole, checked file. false: why says what failed; stop set: gives up, why is "stopped".
///
/// What a stopped or broken-off download (or a killed app) got stays in the .part file, and dest + ".part.json" says
/// which ranges of it are in, so the next fetch to dest goes on there. It starts over when the server has no byte
/// ranges, when the file there is another one (its size, ETag or Last-Modified, or the sha256 asked for) and when the
/// .part or its record is damaged. Both files are removed once the file is in, when it turns out damaged and when the
/// disk is full; a whole, checked file that can't replace dest (another program has dest open) is kept, so the next
/// fetch checks it again and only renames it.
/// @param url Where to fetch it from.
/// @param sha256 The file's SHA-256, lowercase hex.
/// @param dest Where to put it.
/// @param progress Called as progress(got, total) at least 5 times a second, on the calling thread (total 0 if the
///        server didn't say); got includes what was there already.
/// @param stop Set it to give up.
/// @param why What failed, when it failed.
/// @param begun Called once before the first byte as begun(from, over): the bytes there already, and why an earlier
///        download starts over, "" if it doesn't.
/// @return True if dest is in place and checked.
bool fetch(const std::string& url, const std::string& sha256, const std::wstring& dest,
           const std::function<void(uint64_t, uint64_t)>& progress, const std::atomic<bool>& stop, std::string& why,
           const std::function<void(uint64_t, const std::string&)>& begun = nullptr);

/// Removes what an unfinished download to dest left: the .part file and its record.
/// @param dest Where the file would have gone.
/// @param unused_for Only if nothing was added to it for this long.
/// @return True if there was one and it's gone.
bool discard(const std::wstring& dest, std::chrono::hours unused_for = std::chrono::hours(0));

/// A download's rate over the last few seconds: reacts to changes without jumping with every read.
class Rate {
public:
    /// @param window How many seconds the rate looks back.
    explicit Rate(double window = 5) : window_(window) {}
    /// Notes the progress.
    /// @param seconds Since the download started.
    /// @param got Bytes so far.
    void add(double seconds, uint64_t got);
    /// @return Bytes per second over the window; 0 until there are two samples a moment apart.
    double bytes_per_second() const;

private:
    double window_;                                    ///< seconds looked back
    std::deque<std::pair<double, uint64_t>> samples_;  ///< (seconds, got), oldest first, one at or before the window
};

/// How a download is going, for people: `42% of 1462 MB, 12.3 MB/s, about 1 min 05 s left`.
/// @param got Bytes so far.
/// @param total The size; 0 if the server didn't say (then: `120 MB, 12.3 MB/s, time left unknown`).
/// @param bytes_per_second Rate::bytes_per_second(); 0 leaves out the rate and the time left.
/// @return The text.
std::string describe(uint64_t got, uint64_t total, double bytes_per_second);

/// The time a download has left, in words, for the subtitle's pill: `about 2 minutes left`, `about 1 minute left`,
/// `less than a minute left`.
/// @param got Bytes so far.
/// @param total The size.
/// @param bytes_per_second Rate::bytes_per_second().
/// @return The text; "" if unknown (no size or no rate yet).
std::string time_left(uint64_t got, uint64_t total, double bytes_per_second);

/// @}

}  // namespace rty::download
