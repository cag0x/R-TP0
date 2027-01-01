#pragma once
/// @file
/// The output router: which outputs are on, and sending them the results.
#include <functional>
#include <string>
#include <vector>
#include "rty/core/logging.h"
#include "rty/outputs/output.h"

namespace rty::outputs {

/// @addtogroup host
/// @{

/// Every output the app knows (built-in and plugins), which are on, and where results go.
/// UI thread only: the live pipeline posts its results to the UI thread.
class Router {
public:
    /// One output, as "Where subtitles go" lists it.
    struct Row {
        std::string name;            ///< the output's name: a plugin's, or a built-in one's
        std::string version;         ///< its version
        Output* output;              ///< the output; the router doesn't own it
        bool running = false;        ///< whether it's on
        std::string status = "off";  ///< "running", "off", or why it couldn't start
    };

    /// A router without outputs.
    /// @param parent The logger the router's "Outputs" logger is derived from.
    explicit Router(const logging::Logger& parent) : log_("Outputs", parent) {}
    /// Adds an output, off.
    /// @param name Its name, unique among the outputs.
    /// @param version Its version.
    /// @param output The output; must outlive the router.
    void add(const std::string& name, const std::string& version, Output* output);
    /// Starts or stops an output.
    /// @param name The output's name.
    /// @param on Start it (true) or stop it.
    /// @return False if it's unknown or couldn't start (then it stays off).
    bool set_enabled(const std::string& name, bool on);
    /// Sends a result on: to translate if it takes it, else pass_on().
    /// @param result The result.
    void send(const models::Result& result);
    /// Sends a result on past translation: to the proxy if one takes it, else straight to deliver(). For what
    /// translate hands back.
    /// @param result The result.
    void pass_on(const models::Result& result);
    /// Gives a result to every running output, and to observe. For what a proxy hands back; send() for the rest.
    /// @param result The result.
    void deliver(const models::Result& result);
    /// Offered every result first (the translation stage, #87); returns true if it took the result, which it then
    /// hands back, translated or not, through pass_on(). Empty or false: pass_on() at once.
    std::function<bool(const models::Result& result)> translate;
    /// Offered every result after translation (a script hooked in over IPC); returns true if it took the result, which
    /// it then hands back, changed or not, through deliver() or drops. Empty or false: deliver() at once.
    std::function<bool(const models::Result& result)> proxy;
    /// Sees every result deliver() gives the outputs (scripts listening over IPC). Must return quickly.
    std::function<void(const models::Result& result)> observe;
    std::function<void(const std::string& name, bool on)> on_switch;  ///< after set_enabled changes one
    /// Stops every output.
    void stop_all();
    /// Every output, in the order they were added.
    /// @return The outputs.
    const std::vector<Row>& rows() const { return rows_; }
    /// One output.
    /// @param name Its name.
    /// @return Its row, or nullptr if there's none of that name.
    const Row* find(const std::string& name) const;

private:
    logging::Logger log_;    ///< "Outputs"
    std::vector<Row> rows_;  ///< every output
};

/// @}

}  // namespace rty::outputs
