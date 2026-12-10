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
    /// One output, as the Outputs page lists it.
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
    /// Sends a result to every running output.
    /// @param result The result.
    void send(const models::Result& result);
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
