/// @file
/// Implementation of rty/core/download.h.
/// @ingroup core_system
#include "rty/core/download.h"
#include <windows.h>
#include <bcrypt.h>
#include <curl/curl.h>
#include <winhttp.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <nlohmann/json.hpp>
#include <vector>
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

namespace {

/// Connections per download. Measured on a link where Windows holds every connection to a 64 KiB receive window
/// (TCP auto-tuning off, 45 ms to the CDN): 1 -> 1.4 MB/s, 4 -> 5.5, 8 -> 10, 16 -> 19 (issue #35).
constexpr int kParts = 8;

/// One range of the file, written into the .part file at its own offset.
struct Part {
    FILE* out;                ///< the .part file, shared: curl's multi interface calls back on one thread
    uint64_t from;            ///< the range's first byte
    uint64_t at;              ///< where the next byte goes
    uint64_t end;             ///< one past the range's last byte; 0: the whole file, size unknown
    uint64_t* got;            ///< the download's byte count, for progress
    bool* full;               ///< set when a write fails
    CURL* request = nullptr;  ///< the request that fetches it
};

/// curl's write callback: puts the bytes at the part's offset.
/// @param data The bytes.
/// @param one Always 1.
/// @param n How many.
/// @param user The Part.
/// @return The bytes taken; fewer makes curl fail the transfer.
size_t write_part(char* data, size_t one, size_t n, void* user) {
    auto& p = *static_cast<Part*>(user);
    size_t len = one * n;
    if (p.end) {  // only the range asked for, not a whole file or a login page of the network
        long status = 0;
        curl_easy_getinfo(p.request, CURLINFO_RESPONSE_CODE, &status);
        if (status != 206 || p.at + len > p.end) return 0;
    }
    if (_fseeki64(p.out, (long long)p.at, SEEK_SET) || fwrite(data, 1, len, p.out) != len) return *p.full = true, 0;
    p.at += len;
    *p.got += len;
    return len;
}

/// Which file a .part belongs to.
struct Source {
    std::string sha256;   ///< the SHA-256 asked for
    uint64_t size;        ///< its size; 0: unknown
    std::string version;  ///< the server's ETag, or Last-Modified; "" if it says neither
};

/// Writes the .part's record: which file it is and how far each range got. If that fails, the one before stays: it
/// says less than is there, or there's none and the next download starts over.
/// @param path The record.
/// @param source The file.
/// @param parts Its ranges.
void save_record(const std::wstring& path, const Source& source, const std::vector<Part>& parts) {
    nlohmann::json ranges = nlohmann::json::array();
    for (auto& p : parts) ranges.push_back({p.from, p.at, p.end ? p.end : source.size});
    nlohmann::json j = {
        {"sha256", source.sha256}, {"size", source.size}, {"version", source.version}, {"ranges", ranges}};
    std::wstring temp = path + L".tmp";
    std::ofstream out(std::filesystem::path(temp), std::ios::binary);
    out << j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    out.close();
    // Written whole first, so a crash mid-save leaves the old record.
    if (!out || !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) _wremove(temp.c_str());
}

/// Reads the .part's record back.
/// @param path The record.
/// @param part_path The .part file.
/// @param source The file the download is of now.
/// @param parts Its ranges, when it can go on; only from, at and end are set.
/// @return Why it can't go on; "" if it can.
std::string load_record(const std::wstring& path, const std::wstring& part_path, const Source& source,
                        std::vector<Part>& parts) {
    const char* damaged = "the part downloaded before is damaged";
    std::ifstream in{std::filesystem::path(path), std::ios::binary};
    try {
        auto j = nlohmann::json::parse(in);
        std::vector<Part> read;
        uint64_t next = 0, size = j.at("size"), last = 0;
        for (auto& r : j.at("ranges")) {
            Part p{nullptr, r.at(0), r.at(1), r.at(2), nullptr, nullptr};
            if (p.from != next || p.at < p.from || (size && p.at > p.end)) return damaged;
            next = p.end;
            if (p.at > p.from) last = p.at;
            read.push_back(p);
        }
        if (next != size || read.empty()) return damaged;
        if (j.at("sha256") != source.sha256 || size != source.size || j.at("version") != source.version)
            return "the file on the server has changed";
        std::error_code ec;
        auto there = std::filesystem::file_size(part_path, ec);
        if (ec || there < last) return damaged;
        parts = std::move(read);
        return "";
    } catch (const nlohmann::json::exception&) {
        return damaged;
    }
}

/// A header of the answer a request ended with.
/// @param h The request, done.
/// @param name The header.
/// @return Its value; "" if there's none.
std::string header(CURL* h, const char* name) {
    curl_header* found = nullptr;
    return curl_easy_header(h, name, 0, CURLH_HEADER, -1, &found) == CURLHE_OK ? found->value : "";
}

/// The proxy Windows is set to (Settings > Network > Proxy), for curl, which doesn't read it itself.
/// shortcut: a fixed proxy only, no PAC script or auto-detect; use WinHttpGetProxyForUrl when someone needs those.
/// @return host:port, or empty for none.
std::string windows_proxy() {
    WINHTTP_CURRENT_USER_IE_PROXY_CONFIG ie{};
    if (!WinHttpGetIEProxyConfigForCurrentUser(&ie)) return "";
    std::wstring proxy = ie.lpszProxy ? ie.lpszProxy : L"";
    for (auto* s : {ie.lpszProxy, ie.lpszProxyBypass, ie.lpszAutoConfigUrl}) GlobalFree(s);
    // "host:port" for every protocol, or "http=host:port;https=host:port": take the https one.
    if (auto i = proxy.find(L"https="); i != std::wstring::npos)
        proxy = proxy.substr(i + 6);
    else if (proxy.find(L'=') != std::wstring::npos)
        proxy.clear();
    return narrow(proxy.substr(0, proxy.find(L';')));
}

/// The settings every request of a download shares.
/// @param h The request.
/// @param url Where to.
/// @param proxy windows_proxy().
/// @param error Where curl puts what failed (CURL_ERROR_SIZE bytes).
void setup(CURL* h, const std::string& url, const std::string& proxy, char* error) {
    curl_easy_setopt(h, CURLOPT_URL, url.c_str());
    curl_easy_setopt(h, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(h, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(h, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(h, CURLOPT_USERAGENT, "R-TP0");
    curl_easy_setopt(h, CURLOPT_ERRORBUFFER, error);
    curl_easy_setopt(h, CURLOPT_LOW_SPEED_LIMIT, 1L);  // a connection silent for a minute is broken
    curl_easy_setopt(h, CURLOPT_LOW_SPEED_TIME, 60L);
    if (!proxy.empty()) curl_easy_setopt(h, CURLOPT_PROXY, proxy.c_str());
}

/// curl's progress callback for a request that can't be stopped otherwise (the first one): gives up once stop is set.
/// @param stop The download's stop flag.
/// @return Nonzero to give up.
int stop_asked(void* stop, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
    return static_cast<const std::atomic<bool>*>(stop)->load();
}

/// What a failed request says, from curl's error buffer or, failing that, its code.
/// @param code The result.
/// @param error The request's error buffer.
/// @return The reason.
std::string reason(CURLcode code, const char* error) { return *error ? error : curl_easy_strerror(code); }

}  // namespace

bool fetch(const std::string& url, const std::string& sha256, const std::wstring& dest,
           const std::function<void(uint64_t, uint64_t)>& progress, const std::atomic<bool>& stop, std::string& why,
           const std::function<void(uint64_t, const std::string&)>& begun) {
    why.clear();  // the loop below runs while it's empty
    struct Global {
        Global() { curl_global_init(CURL_GLOBAL_DEFAULT); }
        ~Global() { curl_global_cleanup(); }
    } global;
    auto cleanup = [](CURL* h) { curl_easy_cleanup(h); };
    using Easy = std::unique_ptr<CURL, decltype(cleanup)>;
    std::string proxy = windows_proxy();

    // Ask first: the size, whether ranges work, and where the redirects end (each part then goes straight there).
    char error[CURL_ERROR_SIZE] = "";
    Easy head(curl_easy_init(), cleanup);
    setup(head.get(), url, proxy, error);
    curl_easy_setopt(head.get(), CURLOPT_NOBODY, 1L);
    curl_easy_setopt(head.get(), CURLOPT_NOPROGRESS, 0L);  // stop works while it connects, too
    curl_easy_setopt(head.get(), CURLOPT_XFERINFOFUNCTION, stop_asked);
    curl_easy_setopt(head.get(), CURLOPT_XFERINFODATA, const_cast<std::atomic<bool>*>(&stop));
    CURLcode code = curl_easy_perform(head.get());
    if (stop) return why = "stopped", false;
    long status = 0;
    curl_easy_getinfo(head.get(), CURLINFO_RESPONSE_CODE, &status);
    if (code == CURLE_HTTP_RETURNED_ERROR) return why = url + " answered HTTP " + std::to_string(status), false;
    if (code != CURLE_OK) return why = "can't reach " + url + " (" + reason(code, error) + ")", false;
    curl_off_t size = -1;
    curl_easy_getinfo(head.get(), CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &size);
    uint64_t total = size > 0 ? uint64_t(size) : 0, got = 0;
    char* last = nullptr;
    curl_easy_getinfo(head.get(), CURLINFO_EFFECTIVE_URL, &last);
    std::string target = last ? last : url;
    bool ranged = total && header(head.get(), "Accept-Ranges") == "bytes";
    Source source{sha256, total, header(head.get(), "ETag")};
    if (source.version.empty()) source.version = header(head.get(), "Last-Modified");

    // Go on with what an earlier download left, if it's of this file.
    std::wstring part_path = dest + L".part", record_path = part_path + L".json";
    std::vector<Part> part;
    std::string over;
    std::error_code ec;
    if (std::filesystem::exists(part_path, ec))
        over = ranged ? load_record(record_path, part_path, source, part) : "the server can't continue a download";
    if (part.empty()) _wremove(record_path.c_str());  // first: it says nothing about the new .part
    bool full = false;
    FILE* out = _wfopen(part_path.c_str(), part.empty() ? L"wb" : L"r+b");
    if (!out) return why = "can't write " + narrow(part_path), false;
    if (part.empty()) {
        int n = ranged ? int(std::min<uint64_t>(kParts, total / (1 << 20) + 1)) : 1;  // at least 1 MiB each
        for (int i = 0; i < n; ++i) {
            uint64_t from = total * i / n;
            part.push_back({nullptr, from, from, ranged ? total * (i + 1) / n : 0, nullptr, nullptr});
        }
    }
    for (auto& p : part) got += p.at - p.from, p.out = out, p.got = &got, p.full = &full;
    if (begun) begun(got, over);
    const int parts = int(part.size());
    int running = 0;
    std::vector<Easy> easy;
    std::vector<std::array<char, CURL_ERROR_SIZE>> errors(parts);
    std::unique_ptr<CURLM, decltype(&curl_multi_cleanup)> multi(curl_multi_init(), curl_multi_cleanup);
    for (int i = 0; i < parts; ++i) {
        if (ranged && part[i].at == part[i].end) continue;  // this one is in already
        ++running;
        auto& h = easy.emplace_back(curl_easy_init(), cleanup);
        part[i].request = h.get();
        errors[i][0] = 0;
        setup(h.get(), target, proxy, errors[i].data());
        curl_easy_setopt(h.get(), CURLOPT_WRITEFUNCTION, write_part);
        curl_easy_setopt(h.get(), CURLOPT_WRITEDATA, &part[i]);
        curl_easy_setopt(h.get(), CURLOPT_PRIVATE, errors[i].data());
        std::string range = std::to_string(part[i].at) + "-" + std::to_string(part[i].end - 1);
        if (ranged) curl_easy_setopt(h.get(), CURLOPT_RANGE, range.c_str());  // curl copies it
        curl_multi_add_handle(multi.get(), h.get());
    }
    ULONGLONG saved = GetTickCount64();
    while (running && why.empty() && !stop) {
        curl_multi_perform(multi.get(), &running);
        if (GetTickCount64() - saved >= 1000) {  // so a killed app loses a second at most
            if (fflush(out)) full = true, why = "can't write " + narrow(part_path) + " (disk full?)";
            save_record(record_path, source, part);  // after its bytes
            saved = GetTickCount64();
        }
        if (progress) progress(got, total);  // also while nothing arrives, so the rate falls and the time left grows
        int left = 0;
        while (CURLMsg* m = curl_multi_info_read(multi.get(), &left)) {
            if (m->msg != CURLMSG_DONE || m->data.result == CURLE_OK) continue;
            char* buf = nullptr;
            curl_easy_getinfo(m->easy_handle, CURLINFO_PRIVATE, &buf);
            why = full ? "can't write " + narrow(part_path) + " (disk full?)"
                       : "the download broke off (" +
                             (m->data.result == CURLE_WRITE_ERROR ? "the server sent something else"  // write_part()
                                                                  : reason(m->data.result, buf)) +
                             ")";
        }
        if (running && why.empty()) curl_multi_poll(multi.get(), nullptr, 0, 200, nullptr);
    }
    for (auto& h : easy) curl_multi_remove_handle(multi.get(), h.get());
    bool wrote = fclose(out) == 0;
    if (why.empty() && stop) why = "stopped";
    if (why.empty() && total && got != total) why = "the download ended early";
    if (why.empty() && !wrote) why = "can't write " + narrow(part_path);
    bool keep = got && wrote && !full;  // for the next download to go on with
    if (!why.empty() && keep) save_record(record_path, source, part);
    if (why.empty()) {
        // The parts arrive out of order, so the hash reads the finished file back.
        Sha256 sha;
        FILE* in = _wfopen(part_path.c_str(), L"rb");
        std::vector<char> buf(1 << 20);
        for (size_t n; in && (n = fread(buf.data(), 1, buf.size(), in)) > 0;) sha.add(buf.data(), n);
        if (!in || ferror(in)) why = "can't read " + narrow(part_path);
        if (in) fclose(in);
        if (why.empty() && sha.hex() != sha256) why = "the file is damaged (its SHA-256 doesn't match)";
        keep = why.empty();  // whole and checked: kept if it can't be put in place, so the next fetch only renames it
    }
    if (why.empty() && !MoveFileExW(part_path.c_str(), dest.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        why = "can't rename " + narrow(part_path);
        save_record(record_path, source, part);  // every range in
    } else if (why.empty()) {
        keep = false;  // in place: the record goes
    }
    if (!keep) discard(dest);
    return why.empty();
}

bool discard(const std::wstring& dest, std::chrono::hours unused_for) {
    std::wstring part = dest + L".part";
    std::error_code ec;
    auto written = std::filesystem::last_write_time(part, ec);
    if (!ec && unused_for.count() && std::filesystem::file_time_type::clock::now() - written < unused_for) return false;
    bool gone = _wremove(part.c_str()) == 0;
    _wremove((part + L".json").c_str());
    return gone;
}

void Rate::add(double seconds, uint64_t got) {
    samples_.emplace_back(seconds, got);
    while (samples_.size() > 2 && samples_[1].first <= seconds - window_) samples_.pop_front();
}

double Rate::bytes_per_second() const {
    if (samples_.size() < 2) return 0;
    double dt = samples_.back().first - samples_.front().first;
    return dt < 0.5 ? 0 : (samples_.back().second - samples_.front().second) / dt;
}

std::string describe(uint64_t got, uint64_t total, double bytes_per_second) {
    char b[96];
    std::string out = total ? std::to_string(got * 100 / total) + "% of " + std::to_string(total >> 20) + " MB"
                            : std::to_string(got >> 20) + " MB";
    if (bytes_per_second <= 0) return out;
    std::snprintf(b, sizeof b, ", %.1f MB/s", bytes_per_second / (1 << 20));
    out += b;
    if (!total) return out + ", time left unknown";
    auto left = uint64_t((total - std::min(got, total)) / bytes_per_second + 0.5);
    if (left >= 3600)
        std::snprintf(b, sizeof b, ", about %d h %02d min left", int(left / 3600), int(left / 60 % 60));
    else if (left >= 60)
        std::snprintf(b, sizeof b, ", about %d min %02d s left", int(left / 60), int(left % 60));
    else
        std::snprintf(b, sizeof b, ", about %d s left", int(left));
    return out + b;
}

std::string time_left(uint64_t got, uint64_t total, double bytes_per_second) {
    if (!total || bytes_per_second <= 0) return "";
    int minutes = int((total - std::min(got, total)) / bytes_per_second / 60 + 0.5);
    return minutes < 1 ? "less than a minute left"
                       : "about " + std::to_string(minutes) + (minutes == 1 ? " minute left" : " minutes left");
}

}  // namespace rty::download
