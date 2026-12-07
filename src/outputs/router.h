#pragma once
#include <functional>
#include <string>
#include <vector>
#include "core/logging.h"
#include "outputs/output.h"

namespace rty::outputs {

// Every output the app knows (built-in and plugins), which are on, and where results go.
// shortcut: UI thread only; the live pipeline (build step "Inputs page") must post results to the UI thread.
class Router {
public:
    struct Row {
        std::string name, version;
        Output* output;
        bool running = false;
        std::string status = "off";  // "running", "off", or why it couldn't start
    };

    explicit Router(const logging::Logger& parent) : log_("Outputs", parent) {}
    void add(const std::string& name, const std::string& version, Output* output);  // starts off
    // Starts or stops it. Returns false if it's unknown or couldn't start (then it stays off).
    bool set_enabled(const std::string& name, bool on);
    void send(const models::Result& result);  // to every running output
    std::function<void(const std::string& name, bool on)> on_switch;  // after set_enabled changes one
    void stop_all();
    const std::vector<Row>& rows() const { return rows_; }
    const Row* find(const std::string& name) const;

private:
    logging::Logger log_;
    std::vector<Row> rows_;
};

}  // namespace rty::outputs
