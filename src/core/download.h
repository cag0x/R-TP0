#pragma once
// Model downloads: HTTPS through WinINet (proxy settings and redirects as Windows does them), SHA-256 through CNG.
#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

namespace rty::download {

// SHA-256 of bytes fed in pieces.
class Sha256 {
public:
    Sha256();
    ~Sha256();
    void add(const void* data, size_t size);
    std::string hex();  // lowercase; ends the hash
private:
    void* alg_ = nullptr;
    void* hash_ = nullptr;
};

// Fetches url into dest: written to dest + ".part", checked against sha256 (lowercase hex), then renamed, so dest is
// only ever a whole, checked file. false: why says what failed, and nothing is left behind. progress(got, total)
// after each piece (total 0 if the server didn't say); stop set: gives up.
bool fetch(const std::string& url, const std::string& sha256, const std::wstring& dest,
           const std::function<void(uint64_t, uint64_t)>& progress, const std::atomic<bool>& stop, std::string& why);

}  // namespace rty::download
