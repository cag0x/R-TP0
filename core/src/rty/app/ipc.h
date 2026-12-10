#pragma once
#include <windows.h>
#include "rty/core/logging.h"
#include <string>

// Line-based text protocol over TCP on 127.0.0.1: one command per line, one reply line back. A connection starts with
// "token <hex>": the token the running app wrote to %LOCALAPPDATA%\R-TP0\ipc-token (only this Windows user can read
// it), so other users' programs and web pages can't drive the app. A wrong token gets "err bad token" and the
// connection is closed.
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
