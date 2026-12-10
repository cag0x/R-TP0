/// @file
/// Implementation of rty/core/download.h.
/// @ingroup core_system
#include "rty/core/download.h"
#include <windows.h>
#include <bcrypt.h>
#include <wininet.h>
#include <cstdio>
#include <memory>
#include "rty/core/utf8.h"

namespace rty::download {

Sha256::Sha256() {
    BCryptOpenAlgorithmProvider((BCRYPT_ALG_HANDLE*)&alg_, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
    BCryptCreateHash(alg_, (BCRYPT_HASH_HANDLE*)&hash_, nullptr, 0, nullptr, 0, 0);
}

Sha256::~Sha256() {
    if (hash_) BCryptDestroyHash(hash_);
    if (alg_) BCryptCloseAlgorithmProvider(alg_, 0);
}

void Sha256::add(const void* data, size_t size) { BCryptHashData(hash_, (PUCHAR)data, (ULONG)size, 0); }

std::string Sha256::hex() {
    unsigned char digest[32];
    BCryptFinishHash(hash_, digest, sizeof digest, 0);
    std::string out;
    char b[3];
    for (unsigned char c : digest) std::snprintf(b, sizeof b, "%02x", c), out += b;
    return out;
}

bool fetch(const std::string& url, const std::string& sha256, const std::wstring& dest,
           const std::function<void(uint64_t, uint64_t)>& progress, const std::atomic<bool>& stop, std::string& why) {
    auto close = [](HINTERNET h) { InternetCloseHandle(h); };
    std::unique_ptr<void, decltype(close)> net(
        InternetOpenW(L"R-TP0", INTERNET_OPEN_TYPE_PRECONFIG, nullptr, nullptr, 0), close);
    if (!net) return why = "no internet access (WinINet error " + std::to_string(GetLastError()) + ")", false;
    std::unique_ptr<void, decltype(close)> in(
        InternetOpenUrlW(net.get(), widen(url).c_str(), nullptr, 0,
                         INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_UI, 0),
        close);
    if (!in) return why = "can't reach " + url + " (WinINet error " + std::to_string(GetLastError()) + ")", false;
    DWORD status = 0, len = sizeof status;
    HttpQueryInfoW(in.get(), HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &status, &len, nullptr);
    if (status != 200) return why = url + " answered HTTP " + std::to_string(status), false;
    wchar_t text[32] = L"0";
    len = sizeof text;
    HttpQueryInfoW(in.get(), HTTP_QUERY_CONTENT_LENGTH, text, &len, nullptr);
    uint64_t total = wcstoull(text, nullptr, 10), got = 0;

    std::wstring part = dest + L".part";
    FILE* out = _wfopen(part.c_str(), L"wb");
    if (!out) return why = "can't write " + narrow(part), false;
    Sha256 sha;
    static char buf[1 << 16];  // shortcut: one download at a time (the app runs one), make it local for more
    DWORD n = 0;
    bool ok = true;
    while ((ok = InternetReadFile(in.get(), buf, sizeof buf, &n)) && n > 0 && !stop) {
        if (fwrite(buf, 1, n, out) != n) {
            why = "can't write " + narrow(part) + " (disk full?)";
            break;
        }
        sha.add(buf, n);
        if (progress) progress(got += n, total);
    }
    bool wrote = fclose(out) == 0 && why.empty();
    if (!ok)
        why = "the download broke off (WinINet error " + std::to_string(GetLastError()) + ")";
    else if (stop)
        why = "stopped";
    else if (wrote && total && got != total)
        why = "the download ended early";
    else if (wrote && sha.hex() != sha256)
        why = "the file is damaged (its SHA-256 doesn't match)";
    else if (wrote && !MoveFileExW(part.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING))
        why = "can't rename " + narrow(part);
    else if (!wrote && why.empty())
        why = "can't write " + narrow(part);
    if (why.empty()) return true;
    _wremove(part.c_str());
    return false;
}

}  // namespace rty::download
