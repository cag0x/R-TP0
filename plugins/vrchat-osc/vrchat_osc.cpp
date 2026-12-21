/// @file
/// The VRChat chatbox output: shows what the subtitle shows in VRChat's chatbox, over OSC (UDP). chatbox.h decides
/// what to send and when; this file holds the settings page, the sending thread and the socket.
/// @ingroup plugin_vrchat_osc
#include <winsock2.h>
#include <ws2tcpip.h>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include "chatbox.h"
#include "rty/plugins/plugin_api.h"

namespace {

using rty::plugins::Field;

/// The steady clock.
/// @return Milliseconds.
int64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

/// The output: settings page, sending thread, socket.
class VrchatOsc : public rty::outputs::Output {
public:
    /// Registers the settings page.
    /// @param host What the app offers the plugin.
    explicit VrchatOsc(rty::plugins::Host& host) : host_(host), log_("Chatbox", host.log()) {
        rty::plugins::SettingsPage page;
        page.title = "VRChat chatbox";
        // key, label, type, default, min, max, choices, advanced, description, group
        Field wait{"interval_ms",
                   "Wait between messages",
                   Field::Type::Int,
                   "1500",
                   1000,
                   5000,
                   {"1000", "1500", "2000", "3000", "5000"},
                   false,
                   "VRChat drops messages sent faster than this"};
        wait.choice_labels = {"1 second", "1.5 seconds", "2 seconds", "3 seconds", "5 seconds"};
        page.fields = {
            {"send_now",
             "Send right away",
             Field::Type::Bool,
             "true",
             0,
             0,
             {},
             false,
             "Off: the text waits in VRChat's keyboard for you to send it"},
            {"sound",
             "Play VRChat's message sound",
             Field::Type::Bool,
             "false",
             0,
             0,
             {},
             false,
             "VRChat plays its chat sound with each message"},
            wait,
            {"host",
             "Address",
             Field::Type::Text,
             "127.0.0.1",
             0,
             0,
             {},
             true,
             "Where VRChat listens (OSC). Change only if you changed it in VRChat",
             "Connection"},
            {"port",
             "Port",
             Field::Type::Int,
             "9000",
             1,
             65535,
             {},
             true,
             "VRChat's OSC port. Change only if you changed it in VRChat",
             "Connection"},
        };
        page.on_change = [this](const std::string& key, const std::string& value) {
            std::lock_guard<std::mutex> lock(mutex_);
            if (key == "send_now") send_now_ = value == "true";
            if (key == "sound") sound_ = value == "true";
            if (key == "host") host_name_ = value;
            if (key == "port") port_ = value;
            if (key == "interval_ms") interval_ms_ = std::stoi(value);  // safe: the app only passes valid values
        };
        host.register_settings_page(page);
    }
    /// Stops the thread if it still runs.
    ~VrchatOsc() override { stop(); }

    /// Starts Winsock and the sending thread with an empty box.
    /// @return False without Winsock.
    bool start() override {
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            LOG_ERROR(log_, "no Winsock");
            return false;
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            chatbox_ = {};  // a fresh box: nothing from before it was off
            stopping_ = false;
        }
        thread_ = std::thread([this] { run(); });
        return true;
    }

    /// Hands the result to the chatbox and wakes the thread; never blocks on the network.
    /// @param r The result.
    void on_result(const rty::models::Result& r) override {
        auto subtitle = host_.subtitle();  // UI thread, as on_result
        std::lock_guard<std::mutex> lock(mutex_);
        linger_ms_ = subtitle.linger_ms;
        chatbox_.on_result(r, subtitle.sentences, now_ms());
        wake_.notify_one();
    }

    /// Stops the sending thread and Winsock.
    void stop() override {
        if (!thread_.joinable()) return;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
        }
        wake_.notify_one();
        thread_.join();
        WSACleanup();
    }

private:
    /// The sending thread: polls the chatbox every 50 ms or when a result comes, and sends what it says.
    void run() {
        std::unique_lock<std::mutex> lock(mutex_);
        while (!stopping_) {
            std::string text = chatbox_.poll(now_ms(), linger_ms_, interval_ms_);
            if (!text.empty()) {
                std::string packet = rty::vrchat::chatbox_packet(text, send_now_, sound_ && chatbox_.first());
                std::string host = host_name_, port = port_;
                lock.unlock();
                send(host, port, packet);
                lock.lock();
            }
            wake_.wait_for(lock, std::chrono::milliseconds(50));  // also the linger and interval clock
        }
    }

    /// Sends one packet. The address is resolved on every send (every 1.5 s at most), so a changed host or port
    /// applies at once. Logs only when sending starts or stops working.
    /// @param host Host name or address.
    /// @param port UDP port.
    /// @param packet The payload.
    void send(const std::string& host, const std::string& port, const std::string& packet) {
        addrinfo hints{}, *found = nullptr;
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_DGRAM;
        bool ok = getaddrinfo(host.c_str(), port.c_str(), &hints, &found) == 0;
        if (ok) {
            SOCKET s = socket(found->ai_family, SOCK_DGRAM, IPPROTO_UDP);
            ok = s != INVALID_SOCKET && sendto(s, packet.data(), (int)packet.size(), 0, found->ai_addr,
                                               (int)found->ai_addrlen) == (int)packet.size();
            if (s != INVALID_SOCKET) closesocket(s);
            freeaddrinfo(found);
        }
        if (ok == failing_) {  // log changes only, not every message
            if (ok)
                LOG_INFO(log_, "sending to %s:%s again", host.c_str(), port.c_str());
            else
                LOG_WARN(log_, "can't send to %s:%s (error %d)", host.c_str(), port.c_str(), WSAGetLastError());
        }
        failing_ = !ok;
        LOG_DEBUG(log_, "sent %zu bytes", packet.size());
    }

    rty::plugins::Host& host_;             ///< the app
    rty::logging::Logger log_;             ///< [Chatbox][vrchat-osc]...
    std::mutex mutex_;                     ///< guards the members below, except failing_ and thread_
    std::condition_variable wake_;         ///< wakes the thread: a result, or stop
    rty::vrchat::Chatbox chatbox_;         ///< what to send and when
    bool stopping_ = false;                ///< the thread should end
    bool send_now_ = true;                 ///< setting: show at once, not in the keyboard
    bool sound_ = false;                   ///< setting: play VRChat's sound
    std::string host_name_ = "127.0.0.1";  ///< setting: where VRChat listens
    std::string port_ = "9000";            ///< setting: its OSC port
    int interval_ms_ = 1500;               ///< setting: least time between messages
    int linger_ms_ = 0;                    ///< the subtitle's linger time, as of the last result
    bool failing_ = false;                 ///< the thread's own: the last send failed
    std::thread thread_;                   ///< the sending thread
};

}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::outputs::Output*>(new VrchatOsc(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::outputs::Output*>(object); }
