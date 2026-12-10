#pragma once
#include <string>
#include "rty/core/logging.h"

namespace rty::app {

// On a crash (an SEH exception like an access violation, or an uncaught C++ exception), anywhere in the process,
// plugins included: logs the reason and a stack trace (module+offset per frame; tools/symbolize.sh names them),
// writes a minidump to dump_path, and exits without Windows' "stopped working" box.
void install_crash_handler(const std::wstring& dump_path, const logging::Logger& parent);

}  // namespace rty::app
