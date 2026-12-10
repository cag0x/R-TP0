#pragma once
/// @file
/// Model downloads: HTTPS through libcurl over several connections at once (with Windows' Schannel and proxy setting),
/// SHA-256 through CNG.
#include <atomic>
#include <cstdint>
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
/// only ever a whole, checked file. false: why says what failed, and nothing is left behind. progress(got, total)
/// after each piece (total 0 if the server didn't say); stop set: gives up.
/// @param url Where to fetch it from.
/// @param sha256 The file's SHA-256, lowercase hex.
/// @param dest Where to put it.
/// @param progress Called as progress(got, total) after each piece, on the calling thread.
/// @param stop Set it to give up.
/// @param why What failed, when it failed.
/// @return True if dest is in place and checked.
bool fetch(const std::string& url, const std::string& sha256, const std::wstring& dest,
           const std::function<void(uint64_t, uint64_t)>& progress, const std::atomic<bool>& stop, std::string& why);

/// @}

}  // namespace rty::download
