#pragma once
#include "rty/models/engine.h"

namespace rty::outputs {

class Output {
public:
    virtual ~Output() = default;
    virtual bool start() = 0;  // false: can't start; the reason is logged and shown on the Outputs page
    virtual void on_result(const models::Result& result) = 0;  // must return quickly: no blocking I/O
    virtual void stop() = 0;
};

}  // namespace rty::outputs
