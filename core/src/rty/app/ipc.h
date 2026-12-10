#pragma once
/// @file
/// The app's IPC: one command per line over TCP on 127.0.0.1, for tests and `r-tp0.exe --send`.
#include <windows.h>
#include "rty/core/logging.h"
#include <string>

/// @addtogroup app
/// @{

/// Line-based text protocol over TCP on 127.0.0.1: one command per line, one reply line back. A connection starts with
/// `token <hex>`: the token the running app wrote to `%LOCALAPPDATA%\R-TP0\ipc-token` (only this Windows user can read
/// it), so other users' programs and web pages can't drive the app. A wrong token gets "err bad token" and the
/// connection is closed.
constexpr unsigned short IPC_PORT = 47800;

/// Message the server sends (with SendMessage) to the UI window for each command.
/// wParam: unused. lParam: IpcCommand*. The UI thread fills in reply.
constexpr UINT WM_IPC_COMMAND = WM_APP + 1;
/// One command, from the listener thread to the UI thread.
struct IpcCommand {
    std::string line;   ///< in: the command line, without newline
    std::string reply;  ///< out: one line, starts with "ok" or "err"
};

/// Starts the listener thread.
/// @param ui The window that gets WM_IPC_COMMAND.
/// @param parent The logger the listener's [Ipc] logger is derived from.
/// @return False if the port could not be bound.
bool ipc_serve(HWND ui, const rty::logging::Logger& parent);

/// Client: sends one command to a running instance.
/// @param line The command, without newline.
/// @param reply Gets the reply line.
/// @return False if no instance is listening.
bool ipc_send(const std::string& line, std::string& reply);

/// @}
