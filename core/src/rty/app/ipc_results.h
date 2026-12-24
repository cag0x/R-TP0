#pragma once
/// @file
/// Results over IPC: scripts that listen to every result, and one that may sit between the pipeline and the outputs
/// as a proxy, changing or dropping results (docs/pages/ipc.md, "Results").
/// @ingroup app
#include <windows.h>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include "rty/core/logging.h"
#include "rty/models/engine.h"

namespace rty::app {

/// A result as scripts get it: one JSON object on one line, `{"id":..,"text":..,"flags":["final",..],"language":..,
/// "confidence":..,"start_ms":..,"end_ms":..}`, and `"unsure":0..255` for a partial one (models::unsure()).
/// @param r The result.
/// @param id Its number, for the proxy's reply; 0 leaves it out.
/// @return The line, without line break.
std::string result_json(const models::Result& r, uint64_t id);

/// Reads a proxy's reply to a result: the same JSON object, `id` required. Fields it leaves out keep the result's;
/// `"drop": true` drops it.
/// @param line The reply.
/// @param base The result it answers.
/// @param id Gets the reply's id.
/// @param drop Gets whether to drop the result.
/// @param out Gets the result to deliver.
/// @param why Gets what's wrong, if it isn't valid.
/// @return False if the reply isn't valid JSON with an id.
bool parse_reply(const std::string& line, const models::Result& base, uint64_t& id, bool& drop, models::Result& out,
                 std::string& why);

/// The scripts connected for results: any number of listeners, and at most one proxy. The UI thread hands results
/// in (proxy(), observe()) without waiting; each connection's own thread sends them, and the proxy's posts what comes
/// back to the UI thread for Router::deliver().
class ResultStreams {
public:
    /// Streams that post the proxy's results to ui.
    /// @param ui The window that gets deliver_msg, its lParam a new models::Result* to deliver (and delete).
    /// @param deliver_msg The message.
    /// @param parent The logger the streams' derives from.
    ResultStreams(HWND ui, UINT deliver_msg, const logging::Logger& parent)
        : ui_(ui), deliver_msg_(deliver_msg), log_("Results", parent) {}
    /// Serves a connection that asked for results, on its own thread, until it closes.
    /// @param socket The connection (a SOCKET), past its token.
    /// @param command `results listen`, or `results proxy [timeout_ms]` (default 1000).
    /// @return False if command isn't one of those, or a proxy is already connected; the reply says why.
    bool serve(uintptr_t socket, const std::string& command);
    /// Offers a result to the proxy (UI thread).
    /// @param r The result.
    /// @return True if a proxy took it: it comes back through deliver_msg, or not if dropped.
    bool proxy(const models::Result& r);
    /// Hands a delivered result to every listener (UI thread).
    /// @param r The result.
    void observe(const models::Result& r);

private:
    /// One connection's queue.
    struct Stream {
        std::mutex mutex;                  ///< guards the members below
        std::condition_variable wake;      ///< a result came, or the stream closed
        std::deque<models::Result> queue;  ///< results to send, oldest first
        bool closed = false;               ///< the connection is gone
    };
    /// Sends a listener its results until the connection fails.
    /// @param s The socket.
    /// @param stream Its queue.
    void listen_loop(uintptr_t s, Stream& stream);
    /// Sends the proxy each result and posts its reply, or the result as it was when no reply comes in time.
    /// @param s The socket.
    /// @param stream Its queue.
    /// @param timeout_ms How long to wait for each reply.
    void proxy_loop(uintptr_t s, Stream& stream, int timeout_ms);
    /// Posts a result to the UI thread for Router::deliver().
    /// @param r The result.
    void post(const models::Result& r);

    HWND ui_;                                         ///< gets deliver_msg_
    UINT deliver_msg_;                                ///< lParam: a models::Result* to deliver
    logging::Logger log_;                             ///< "Results"
    std::mutex mutex_;                                ///< guards the members below
    std::vector<std::shared_ptr<Stream>> listeners_;  ///< every listener
    std::shared_ptr<Stream> proxy_;                   ///< the proxy, or nullptr
};

}  // namespace rty::app
