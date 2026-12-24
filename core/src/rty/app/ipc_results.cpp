/// @file
/// Implementation of rty/app/ipc_results.h.
/// @ingroup app
#include <winsock2.h>
#include "rty/app/ipc_results.h"
#include <algorithm>
#include <chrono>
#include <nlohmann/json.hpp>

namespace rty::app {

/// The flags scripts see, by name.
static const std::pair<uint32_t, const char*> FLAGS[] = {{models::RESULT_PARTIAL, "partial"},
                                                         {models::RESULT_FINAL, "final"},
                                                         {models::RESULT_CLEAR, "clear"},
                                                         {models::RESULT_NEW_PARAGRAPH, "paragraph"},
                                                         {models::RESULT_LATE, "late"}};  // a proxy keeps it (#175)

/// Most results a listener may fall behind by; past that the oldest are dropped, so a stuck script costs no memory.
constexpr size_t MAX_QUEUE = 1000;

std::string result_json(const models::Result& r, uint64_t id) {
    nlohmann::json j = {{"text", r.text},         {"flags", nlohmann::json::array()},
                        {"language", r.language}, {"confidence", r.confidence},
                        {"start_ms", r.start_ms}, {"end_ms", r.end_ms}};
    if (id) j["id"] = id;
    for (auto& f : FLAGS)
        if (r.flags & f.first) j["flags"].push_back(f.second);
    if (r.flags & models::RESULT_PARTIAL) j["unsure"] = models::unsure(r);
    return j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

bool parse_reply(const std::string& line, const models::Result& base, uint64_t& id, bool& drop, models::Result& out,
                 std::string& why) {
    try {
        auto j = nlohmann::json::parse(line);
        id = j.at("id").get<uint64_t>();
        drop = j.value("drop", false);
        out = base;
        out.text = j.value("text", base.text);
        out.language = j.value("language", base.language);
        out.confidence = j.value("confidence", base.confidence);
        out.start_ms = j.value("start_ms", base.start_ms);
        out.end_ms = j.value("end_ms", base.end_ms);
        if (j.contains("flags")) {
            out.flags = 0;
            for (auto& name : j["flags"]) {
                bool known = false;
                for (auto& f : FLAGS)
                    if (name == f.second) out.flags |= f.first, known = true;
                if (!known) throw std::runtime_error("unknown flag " + name.dump());
            }
        }
        models::set_unsure(out, out.flags & models::RESULT_PARTIAL ? j.value("unsure", models::unsure(base)) : 0);
        return true;
    } catch (const std::exception& e) {
        why = e.what();
        return false;
    }
}

/// Sends a whole line.
/// @param s The socket.
/// @param line Without line break.
/// @return False if the connection failed.
static bool send_line(SOCKET s, const std::string& line) {
    std::string data = line + "\n";
    for (size_t sent = 0; sent < data.size();) {
        int n = send(s, data.data() + sent, (int)(data.size() - sent), 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

bool ResultStreams::serve(uintptr_t socket, const std::string& command) {
    SOCKET s = (SOCKET)socket;
    bool is_proxy = command.rfind("results proxy", 0) == 0;
    if (command != "results listen" && !is_proxy) {
        send_line(s, "err usage: results listen|proxy [timeout_ms]");
        return false;
    }
    int timeout_ms = 1000;
    if (is_proxy && command.size() > 14) {
        try {
            timeout_ms = std::stoi(command.substr(14));
        } catch (...) {
            timeout_ms = -1;
        }
        if (timeout_ms < 1 || timeout_ms > 60000) {
            send_line(s, "err timeout_ms must be a whole number from 1 to 60000");
            return false;
        }
    }
    auto stream = std::make_shared<Stream>();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (is_proxy && proxy_) {
            send_line(s, "err a proxy is already connected");
            return false;
        }
        (is_proxy ? proxy_ : (listeners_.push_back(stream), stream)) = stream;
    }
    LOG_INFO(log_, "a script connected: %s", command.c_str());
    if (send_line(s, "ok")) {
        if (is_proxy)
            proxy_loop(socket, *stream, timeout_ms);
        else
            listen_loop(socket, *stream);
    }
    std::deque<models::Result> left;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (proxy_ == stream) proxy_ = nullptr;
        listeners_.erase(std::remove(listeners_.begin(), listeners_.end(), stream), listeners_.end());
        std::lock_guard<std::mutex> lock2(stream->mutex);
        stream->closed = true;
        if (is_proxy) left.swap(stream->queue);
    }
    for (auto& r : left) post(r);  // what the proxy never answered goes on as it was
    LOG_INFO(log_, "a script disconnected: %s", command.c_str());
    return true;
}

bool ResultStreams::proxy(const models::Result& r) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!proxy_) return false;
    std::lock_guard<std::mutex> lock2(proxy_->mutex);
    proxy_->queue.push_back(r);
    proxy_->wake.notify_one();
    return true;
}

void ResultStreams::observe(const models::Result& r) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& l : listeners_) {
        std::lock_guard<std::mutex> lock2(l->mutex);
        if (l->queue.size() == MAX_QUEUE) l->queue.pop_front();
        l->queue.push_back(r);
        l->wake.notify_one();
    }
}

void ResultStreams::post(const models::Result& r) {
    PostMessageW(ui_, deliver_msg_, 0, (LPARAM) new models::Result(r));
}

void ResultStreams::listen_loop(uintptr_t s, Stream& stream) {
    std::unique_lock<std::mutex> lock(stream.mutex);
    while (true) {
        // A listener sends nothing: wake now and then to notice it hung up.
        stream.wake.wait_for(lock, std::chrono::seconds(1), [&] { return !stream.queue.empty(); });
        if (stream.queue.empty()) {
            fd_set set;
            FD_ZERO(&set);
            FD_SET((SOCKET)s, &set);
            timeval none{};
            char ignored[256];  // a listener has nothing to say: what it sends is dropped
            if (select(0, &set, nullptr, nullptr, &none) == 1 && recv((SOCKET)s, ignored, sizeof ignored, 0) <= 0)
                return;  // closed
            continue;
        }
        models::Result r = stream.queue.front();
        stream.queue.pop_front();
        lock.unlock();
        bool ok = send_line((SOCKET)s, result_json(r, 0));
        lock.lock();
        if (!ok) return;
    }
}

/// Whether the other end closed the socket (or it broke), looked at without waiting and without taking any data.
/// @param s The socket.
/// @return True if it's gone.
static bool socket_gone(SOCKET s) {
    fd_set readable;
    FD_ZERO(&readable);
    FD_SET(s, &readable);
    timeval now{0, 0};
    if (select(0, &readable, nullptr, nullptr, &now) <= 0) return false;  // nothing to read: still there
    char c;
    int n = recv(s, &c, 1, MSG_PEEK);
    return n == 0 || (n < 0 && WSAGetLastError() != WSAEWOULDBLOCK && WSAGetLastError() != WSAETIMEDOUT);
}

void ResultStreams::proxy_loop(uintptr_t socket, Stream& stream, int timeout_ms) {
    SOCKET s = (SOCKET)socket;
    DWORD wait = (DWORD)timeout_ms;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof wait);
    std::string buffer;  // what came in past the last whole line
    uint64_t next_id = 1;
    std::unique_lock<std::mutex> lock(stream.mutex);
    while (true) {
        // While no result comes, look at the socket now and then: a script gone meanwhile frees the proxy's place
        // at once, so it can connect again (#240).
        if (!stream.wake.wait_for(lock, std::chrono::milliseconds(200), [&] { return !stream.queue.empty(); })) {
            lock.unlock();
            bool gone = socket_gone(s);
            lock.lock();
            if (gone) return;
            continue;
        }
        models::Result r = stream.queue.front();
        stream.queue.pop_front();
        lock.unlock();
        uint64_t id = next_id++;
        if (!send_line(s, result_json(r, id))) {
            post(r);
            return;
        }
        // Wait for the reply with this id; older ones came too late and are skipped.
        auto deadline = GetTickCount64() + timeout_ms;
        bool answered = false;
        while (!answered && GetTickCount64() < deadline) {
            size_t nl = buffer.find('\n');
            if (nl == std::string::npos) {
                char chunk[4096];
                int n = recv(s, chunk, sizeof chunk, 0);
                if (n == 0 || (n < 0 && WSAGetLastError() != WSAETIMEDOUT)) {
                    post(r);
                    return;  // the script is gone
                }
                if (n > 0) buffer.append(chunk, n);
                continue;
            }
            std::string line = buffer.substr(0, nl);
            buffer.erase(0, nl + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            uint64_t got = 0;
            bool drop = false;
            models::Result out;
            std::string why;
            if (!parse_reply(line, r, got, drop, out, why)) {
                LOG_WARN(log_, "the proxy's reply isn't valid (%s)", why.c_str());
                LOG_TRACE(log_, "the invalid reply: %s", line.c_str());  // may hold text: only at trace (privacy)
                continue;
            }
            if (got != id) continue;  // a late reply to a result already passed on
            answered = true;
            if (!drop) post(out);
        }
        if (!answered) {
            LOG_DEBUG(log_, "the proxy didn't answer result %llu in %d ms: passed on as it was", (unsigned long long)id,
                      timeout_ms);
            post(r);
        }
        lock.lock();
    }
}

}  // namespace rty::app
