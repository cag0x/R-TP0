/// @file
/// Implementation of rty/app/crash.h.
/// @ingroup app
#include "rty/app/crash.h"
#include <windows.h>
#include <dbghelp.h>
#include <cstdlib>
#include <exception>
#include "rty/core/utf8.h"

namespace rty::app {

static std::wstring g_dump_path;          ///< install_crash_handler()'s dump_path
static logging::Logger* g_log = nullptr;  ///< the crash handler's logger

/// Where a code address is, as tools/symbolize.sh reads it.
/// @param pc The address.
/// @return The module's file name and the offset in it, e.g. "r-tp0.exe+0x1a2b".
static std::string where(DWORD64 pc) {
    HMODULE module = nullptr;
    wchar_t path[MAX_PATH] = L"?";
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCWSTR)pc, &module))
        GetModuleFileNameW(module, path, MAX_PATH);
    std::wstring name(path);
    char offset[32];
    snprintf(offset, sizeof offset, "+0x%llx", (unsigned long long)(pc - (DWORD64)module));
    return narrow(name.substr(name.find_last_of(L'\\') + 1)) + offset;
}

/// shortcut: if the crash happens while the log lock is held, this deadlocks instead of exiting; fine until it happens.
/// Logs the reason and the stack trace, and writes the minidump.
/// @param context The crashed thread's registers, where the stack walk starts.
/// @param exception The exception, for the minidump; nullptr if there's none (std::terminate).
/// @param reason What happened, for the log.
static void dump(CONTEXT* context, EXCEPTION_POINTERS* exception, const char* reason) {
    LOG_ERROR(*g_log, "crashed: %s", reason);
    CONTEXT c = *context;  // walked with the x64 unwind tables MinGW emits
    for (int i = 0; i < 64 && c.Rip; ++i) {
        LOG_ERROR(*g_log, "  #%d %s", i, where(c.Rip).c_str());
        DWORD64 base;
        PRUNTIME_FUNCTION f = RtlLookupFunctionEntry(c.Rip, &base, nullptr);
        if (f) {
            void* handler_data;
            DWORD64 frame;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, f, &c, &handler_data, &frame, nullptr);
        } else {  // leaf function: the return address is on top of the stack
            c.Rip = *(DWORD64*)c.Rsp;
            c.Rsp += 8;
        }
    }
    HANDLE file = CreateFileW(g_dump_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    MINIDUMP_EXCEPTION_INFORMATION info{GetCurrentThreadId(), exception, FALSE};
    if (file != INVALID_HANDLE_VALUE &&
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal, exception ? &info : nullptr,
                          nullptr, nullptr))
        LOG_ERROR(*g_log, "minidump written to %s", narrow(g_dump_path).c_str());
    else
        LOG_ERROR(*g_log, "can't write the minidump to %s", narrow(g_dump_path).c_str());
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
}

/// The unhandled-exception filter: any SEH exception nothing handled, uncaught C++ exceptions included.
/// @param e The exception.
/// @return EXCEPTION_EXECUTE_HANDLER: the process ends.
static LONG WINAPI on_exception(EXCEPTION_POINTERS* e) {
    char reason[128];
    const EXCEPTION_RECORD* r = e->ExceptionRecord;
    if (r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r->NumberParameters >= 2)
        snprintf(reason, sizeof reason, "access violation %s 0x%llx",
                 r->ExceptionInformation[0] ? "writing" : "reading", (unsigned long long)r->ExceptionInformation[1]);
    else if (r->ExceptionCode == 0x20474343)  // "GCC ": a C++ exception nothing caught, e.g. thrown in a window proc
        snprintf(reason, sizeof reason, "uncaught C++ exception");
    else
        snprintf(reason, sizeof reason, "exception 0x%08lx", r->ExceptionCode);
    dump(e->ContextRecord, e, reason);
    return EXCEPTION_EXECUTE_HANDLER;  // ends the process, exit code = the exception code
}

/// The std::terminate handler: a C++ exception that left a noexcept function or a thread.
static void on_terminate() {
    CONTEXT c;
    RtlCaptureContext(&c);
    dump(&c, nullptr, "uncaught C++ exception (std::terminate)");
    _exit(3);
}

void install_crash_handler(const std::wstring& dump_path, const logging::Logger& parent) {
    g_dump_path = dump_path;
    g_log = new logging::Logger("Crash", parent);  // never freed: must outlive everything
    SetUnhandledExceptionFilter(on_exception);
    std::set_terminate(on_terminate);
}

}  // namespace rty::app
