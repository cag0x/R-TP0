/// @file
/// Implementation of rty/outputs/router.h.
/// @ingroup host
#include "rty/outputs/router.h"

namespace rty::outputs {

void Router::add(const std::string& name, const std::string& version, Output* output) {
    rows_.push_back({name, version, output});
}

const Router::Row* Router::find(const std::string& name) const {
    for (auto& r : rows_)
        if (r.name == name) return &r;
    return nullptr;
}

bool Router::set_enabled(const std::string& name, bool on) {
    Row* row = const_cast<Row*>(find(name));
    if (!row) return false;
    if (on == row->running) return true;
    if (!on) {
        row->output->stop();
        row->running = false;
        row->status = "off";
        LOG_INFO(log_, "%s off", name.c_str());
        if (on_switch) on_switch(name, false);
        return true;
    }
    row->running = row->output->start();
    row->status = row->running ? "running" : "couldn't start, see the log";
    if (!row->running) {
        LOG_WARN(log_, "%s couldn't start", name.c_str());
        return false;
    }
    LOG_INFO(log_, "%s on", name.c_str());
    if (on_switch) on_switch(name, true);
    return row->running;
}

void Router::send(const models::Result& result) {
    if (!translate || !translate(result)) pass_on(result);
}

void Router::pass_on(const models::Result& result) {
    if (!proxy || !proxy(result)) deliver(result);
}

void Router::deliver(const models::Result& result) {
    for (auto& r : rows_)
        if (r.running) r.output->on_result(result);
    if (observe) observe(result);
}

void Router::stop_all() {
    for (auto& r : rows_) set_enabled(r.name, false);
}

}  // namespace rty::outputs
