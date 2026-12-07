#pragma once
#include <windows.h>
#include "core/logging.h"
#include <string>

// Line-based text protocol over TCP on 127.0.0.1: one command per line, one reply line back.
// shortcut: fixed port and no auth; any local process can send commands. Add a token if this ships to others.
constexpr unsigned short IPC_PORT = 47800;

// Message the server sends (with SendMessage) to the UI window for each command.
// wParam: unused. lParam: IpcCommand*. The UI thread fills in reply.
constexpr UINT WM_IPC_COMMAND = WM_APP + 1;
struct IpcCommand {
    std::string line;   // in: the command line, without newline
    std::string reply;  // out: one line, starts with "ok" or "err"
};

// Starts the listener thread, logging as [Ipc] under parent. Returns false if the port could not be bound.
bool ipc_serve(HWND ui, const rty::logging::Logger& parent);

// Client: sends one command to a running instance. Returns false if none is listening.
bool ipc_send(const std::string& line, std::string& reply);
