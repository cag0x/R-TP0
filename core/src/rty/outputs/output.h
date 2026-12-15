#pragma once
/// @file
/// The interface of output plugins: where the subtitles' text goes besides the screen.
#include "rty/models/engine.h"

namespace rty::outputs {

/// @addtogroup plugin_api
/// @{

/// An output plugin's object: gets every result while it's started.
class Output {
public:
    virtual ~Output() = default;
    /// Starts sending; called when the user turns the output on.
    /// @return False if it can't start; log the reason, the "Where subtitles go" page only says to see the log.
    virtual bool start() = 0;
    /// One result from the engine. Must return quickly: no blocking I/O.
    /// @param result The result; only valid during the call.
    virtual void on_result(const models::Result& result) = 0;
    /// Stops sending; called when the user turns the output off, and when the app exits.
    virtual void stop() = 0;
};

/// @}

}  // namespace rty::outputs
