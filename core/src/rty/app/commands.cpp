/// @file
/// Implementation of rty/app/commands.h.
/// @ingroup app
#include "rty/app/commands.h"

namespace rty::app::commands {

bool Dispatcher::add(Command command) {
    if (command.name.empty() || command.name.find(' ') != std::string::npos || commands_.count(command.name))
        return false;
    std::string name = command.name;
    commands_.emplace(std::move(name), std::move(command));
    return true;
}

void Dispatcher::reached(Stage stage) {
    if ((int)stage > stage_) stage_ = (int)stage;
}

std::string Dispatcher::dispatch(const std::string& line) const {
    size_t sp = line.find(' ');
    std::string name = line.substr(0, sp), arg = sp == std::string::npos ? "" : line.substr(sp + 1);
    if (closing_) return "err app is closing";
    auto it = commands_.find(name);
    if (it == commands_.end()) {
        if (name == "help") return help();
        return fallback_ ? fallback_(line) : "err unknown command: " + name;
    }
    const Command& c = it->second;
    if ((int)c.needs > stage_) return "err still starting";
    std::string reply = c.run(arg);
    return reply == USAGE ? "err usage: " + c.usage : reply;
}

std::string Dispatcher::help() const {
    std::string out = "ok";
    for (auto& [name, c] : commands_) out += (out == "ok" ? " " : " | ") + c.usage;
    return out;
}

}  // namespace rty::app::commands
