#pragma once
// A small HTTP server for download tests, on 127.0.0.1: serves one generated file (byte i is file_byte(i)) at any
// path, HEAD and GET with byte ranges, one request per connection, each connection slowed to bytes_per_second so a
// test can stop a download partway. corrupt flips one byte, to test that a damaged file is refused.
#include <winsock2.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace test_http {

// The served file's bytes: no runs, so a misplaced range changes the hash.
inline uint8_t file_byte(uint64_t i) { return uint8_t((i * 2654435761ull) >> 13); }

class Server {
public:
    // size: the file's length; bytes_per_second: each connection's speed; ranges: says Accept-Ranges and serves them.
    Server(uint64_t size, uint64_t bytes_per_second, bool ranges = true)
        : rate(bytes_per_second), size_(size), ranges_(ranges) {
        WSADATA d;
        WSAStartup(MAKEWORD(2, 2), &d);
        listen_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        int len = sizeof a;
        bind(listen_, (sockaddr*)&a, sizeof a);  // port 0: any free one
        getsockname(listen_, (sockaddr*)&a, &len);
        port = ntohs(a.sin_port);
        ::listen(listen_, 16);
        accept_ = std::thread([this] {
            for (SOCKET c; (c = accept(listen_, nullptr, nullptr)) != INVALID_SOCKET;) {
                std::lock_guard<std::mutex> lock(mutex_);
                connections_.emplace_back([this, c] { serve(c); });
            }
        });
    }
    ~Server() {
        stop_ = true;
        closesocket(listen_);  // accept() fails: the accept thread ends
        accept_.join();
        for (auto& t : connections_) t.join();
        WSACleanup();
    }
    // The file's URL, name the last part of the path.
    std::string url(const std::string& name) const { return "http://127.0.0.1:" + std::to_string(port) + "/" + name; }

    int port = 0;
    std::atomic<uint64_t> rate;        // each connection's bytes per second, also of those running
    std::atomic<bool> corrupt{false};  // byte size/2 is sent changed
    std::atomic<int> gets{0};          // GET requests so far
    std::atomic<uint64_t> asked{0};    // the bytes they asked for
    std::atomic<bool> page{false};     // a GET gets a web page instead, as from a hotel network's login
    std::atomic<int> version{1};       // its ETag: another number, another file

private:
    void serve(SOCKET c) {
        std::string head;
        char buf[4096];
        for (int n; head.find("\r\n\r\n") == std::string::npos && (n = recv(c, buf, sizeof buf, 0)) > 0;)
            head.append(buf, n);
        bool get = head.rfind("GET ", 0) == 0;
        if (get && page) {
            std::string html(3000, '<');
            html = "HTTP/1.1 200 OK\r\nContent-Length: 3000\r\nConnection: close\r\n\r\n" + html;
            send(c, html.data(), int(html.size()), 0);
            shutdown(c, SD_SEND);
            closesocket(c);
            return;
        }
        uint64_t from = 0, to = size_ - 1;
        bool ranged = false;
        if (size_t r = head.find("Range: bytes="); ranges_ && r != std::string::npos) {
            unsigned long long a = 0, b = 0;
            ranged = std::sscanf(head.c_str() + r + 13, "%llu-%llu", &a, &b) == 2;
            if (ranged) from = a, to = b < size_ ? b : size_ - 1;
        }
        std::string reply = std::string(ranged ? "HTTP/1.1 206 Partial Content" : "HTTP/1.1 200 OK") +
                            "\r\nContent-Length: " + std::to_string(to - from + 1) +
                            (ranges_ ? "\r\nAccept-Ranges: bytes" : "") + "\r\nETag: \"" + std::to_string(version) +
                            "\"" +
                            (ranged ? "\r\nContent-Range: bytes " + std::to_string(from) + "-" + std::to_string(to) +
                                          "/" + std::to_string(size_)
                                    : "") +
                            "\r\nConnection: close\r\n\r\n";
        bool ok = send(c, reply.data(), int(reply.size()), 0) == int(reply.size());
        if (get) ++gets, asked += to - from + 1;
        const uint64_t chunk = 16 * 1024;
        std::vector<char> out(chunk);
        for (uint64_t at = from; ok && get && at <= to && !stop_; at += chunk) {
            uint64_t n = std::min(chunk, to - at + 1);
            for (uint64_t i = 0; i < n; ++i) out[i] = char(file_byte(at + i) ^ (corrupt && at + i == size_ / 2));
            ok = send(c, out.data(), int(n), 0) == int(n);  // fails once the client gave up
            Sleep(DWORD(n * 1000 / rate));
        }
        shutdown(c, SD_SEND);
        closesocket(c);
    }

    uint64_t size_;
    bool ranges_;
    SOCKET listen_;
    std::atomic<bool> stop_{false};
    std::thread accept_;
    std::mutex mutex_;
    std::vector<std::thread> connections_;
};

}  // namespace test_http
