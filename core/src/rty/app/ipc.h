#pragma once
/// @file
/// The app's IPC: one command per line over TCP on 127.0.0.1, for tests and `r-tp0.exe --send`.
#include <windows.h>
#include "rty/core/logging.h"
#include <cstdint>
#include <functional>
#include <string>

/// @addtogroup app
/// @{

/// Line-based text protocol over TCP on 127.0.0.1: one command per line, one reply line back. A connection starts with
/// `token <hex>`: the token the running app wrote to `%LOCALAPPDATA%\R-TP0\ipc-token` (only this Windows user can read
/// it), so other users' programs and web pages can't drive the app. A wrong token gets "err bad token" and the
/// connection is closed.
constexpr unsigned short IPC_PORT = 47800;

/// Sets the port the server listens on and the client connects to (`--ipc-port`), for running several copies at once.
/// Off the default port the token file is `ipc-token-<port>`, so copies don't overwrite each other's.
/// @param port The port; IPC_PORT by default.
void ipc_set_port(unsigned short port);
/// The port set with ipc_set_port().
/// @return The port.
unsigned short ipc_port();

/// Message the server sends (with SendMessage) to the UI window for each command.
/// wParam: unused. lParam: IpcCommand*. The UI thread fills in reply.
constexpr UINT WM_IPC_COMMAND = WM_APP + 1;
/// One command, from the listener thread to the UI thread.
struct IpcCommand {
    std::string line;   ///< in: the command line, without newline
    std::string reply;  ///< out: one line, starts with "ok" or "err"
};

/// Starts the listener thread; each connection gets its own thread, so a long-lived one (results) blocks no other.
/// @param ui The window that gets WM_IPC_COMMAND.
/// @param parent The logger the listener's [Ipc] logger is derived from.
/// @param results Serves a connection whose command starts with `results ` (a SOCKET, the command), on the
///        connection's thread until it ends; empty: such commands go to the UI thread like any other.
/// @return False if the port could not be bound.
bool ipc_serve(HWND ui, const rty::logging::Logger& parent,
               std::function<void(uintptr_t socket, const std::string& command)> results = {});

/// A reply as it goes over the wire: one line, its line breaks written as `\\n` (and `\\r`), the way commands such as
/// `text` take them (#239). A break inside a reply would end it early and shift every later reply on the connection.
/// @param reply The reply as the command made it.
/// @return The reply without line breaks.
std::string ipc_one_line(std::string reply);

/// Client: sends one command to a running instance.
/// @param line The command, without newline.
/// @param reply Gets the reply line; "err the app closed the connection without a reply" if it closed without one.
/// @param limit_ms How long to wait for the reply, which is then "err no reply to `<line>` within <n> ms"; 0: for ever
///        (loading a model takes as long as it takes).
/// @return False if no instance is listening (the connection was refused): not "err bad token" or a lost reply.
bool ipc_send(const std::string& line, std::string& reply, int limit_ms = 0);

/// Client: opens a connection to a running instance and sends the token and a first line, for a connection that
/// stays open (`results listen`). The caller reads the replies and closes it (closesocket).
/// @param line The first command, without newline.
/// @return The connection (a SOCKET), or ~0 if no instance is listening.
uintptr_t ipc_open(const std::string& line);
/// Client: sends a line on a connection from ipc_open().
/// @param socket The connection.
/// @param line Without newline.
void ipc_write(uintptr_t socket, const std::string& line);
/// Client: reads a line from a connection from ipc_open().
/// @param socket The connection.
/// @param line Gets the line, without line break.
/// @param timeout_ms How long to wait for it.
/// @return False if none came in time, or the connection closed.
bool ipc_read(uintptr_t socket, std::string& line, int timeout_ms);
/// Client: closes a connection from ipc_open().
/// @param socket The connection.
void ipc_close(uintptr_t socket);

/// @}
