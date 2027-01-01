#include "rty/app/plugin_commands.h"
#include <nlohmann/json.hpp>
#include "rty/core/gpu.h"
#include "rty/plugins/catalog.h"

namespace rty::app {

std::vector<std::string> plugin_lines(const plugins::Loader& plugins) {
    std::vector<std::string> out;
    for (auto& p : plugins.plugins())
        out.push_back(p.info ? p.name + " " + plugins::kind_name(p.info->kind) + " " + p.info->version
                             : p.name + " REJECTED " + p.error);
    return out;
}

void register_plugin_commands(commands::Dispatcher& dispatcher, plugins::Loader* const& loader,
                              std::vector<plugins::Instance<models::Engine>>& engines,
                              std::vector<plugins::Instance<models::Translator>>& translators,
                              const std::vector<std::wstring>& model_dirs, outputs::Router* const& router,
                              pipeline::Translation* const& translation) {
    using commands::Stage;
    using Arg = const std::string&;
    // every plugin found: loaded ones with kind and version, rejected ones with the reason
    dispatcher.add({"plugins", "plugins", Stage::Plugins, [&loader](Arg) {
                        std::string out = "ok";
                        for (auto& line : plugin_lines(*loader)) out += (out == "ok" ? " " : " | ") + line;
                        return out;
                    }});
    // a loaded plugin's plain name, description and icon
    dispatcher.add({"plugin-info", "plugin-info <plugin>", Stage::Plugins, [&loader](Arg arg) {
                        for (auto& p : loader->plugins())
                            if (p.info && p.name == arg)
                                return std::string("ok display_name=") + p.info->display_name +
                                       " | description=" + p.info->description + " | icon=" + p.info->icon;
                        return "err no loaded plugin named " + arg;
                    }});
    // drives a plugin's instance once: proves the whole ABI round trip
    dispatcher.add({"plugin-test", "plugin-test <engine or translator plugin>", Stage::Plugins,  // not shown
                    [&engines, &translators](Arg arg) {
                        if (auto* engine = instance(engines, arg)) {
                            std::vector<models::Result> results;
                            std::vector<float> second(16000, 0.0f);
                            if (!engine->load(L"")) return std::string("err load failed");
                            engine->process(second.data(), second.size(), results);
                            if (results.empty()) return std::string("err no results");
                            return "ok results=" + std::to_string(results.size()) +
                                   " flags=" + std::to_string(results[0].flags) + " language=" + results[0].language +
                                   " text=" + results[0].text;
                        }
                        if (auto* translator = instance(translators, arg)) {
                            if (!translator->load(L"")) return std::string("err load failed");
                            models::Translation t =
                                translator->translate({"Hello", "en", "de", {{"Hi", "Hallo"}}});  // not shown
                            return std::string(t.status == models::TranslationStatus::Ok ? "ok" : "err") +
                                   " text=" + t.text + " why=" + t.why;
                        }
                        return "err no loaded engine or translator plugin named " + arg +
                               " (outputs: use output and result)";  // not shown
                    }});
    // the translation stage (#87): how it's doing, or on with a translator and a language, or off
    dispatcher.add({"translation", "translation [off | <translator plugin> <language> [model file]]",  // not shown
                    Stage::Plugins, [&translators, &translation](Arg arg) {
                        if (arg == "off") {
                            translation->use(nullptr, "", L"");
                        } else if (!arg.empty()) {
                            size_t sp = arg.find(' '), sp2 = arg.find(' ', sp == std::string::npos ? sp : sp + 1);
                            auto* t = instance(translators, arg.substr(0, sp));
                            if (!t || sp == std::string::npos) return std::string(commands::USAGE);
                            std::string target = arg.substr(sp + 1, sp2 == std::string::npos ? sp2 : sp2 - sp - 1);
                            std::wstring model = sp2 == std::string::npos ? L"" : widen(arg.substr(sp2 + 1));
                            translation->use(t, target, model);
                        }
                        auto s = translation->status();
                        char ms[32];
                        snprintf(ms, sizeof ms, "%.0f", s.last_ms);
                        return std::string("ok state=") + pipeline::Translation::state_name(s.state) +  // not shown
                               " target=" + s.target + " translated=" + std::to_string(s.translated) +
                               " failed=" + std::to_string(s.failed) + " last_ms=" + ms + " why=" + s.why;
                    }});
    // every engine's catalog and the graphics card, as one JSON line (docs/pages/ipc.md)
    dispatcher.add({"models", "models", Stage::Plugins, [&loader, &model_dirs](Arg) {
                        nlohmann::json j = {{"gpu", nullptr}, {"models", nlohmann::json::array()}};
                        if (auto g = gpu_info())
                            j["gpu"] = {
                                {"name", g->name}, {"total_bytes", g->total_bytes}, {"free_bytes", g->free_bytes}};
                        for (auto& c : plugins::model_catalog(*loader, model_dirs))
                            j["models"].push_back({{"engine", c.engine},
                                                   {"name", c.info->name},
                                                   {"download_bytes", c.info->download_bytes},
                                                   {"vram_bytes", c.info->vram_bytes},
                                                   {"license", c.info->license},
                                                   {"on_disk", !c.path.empty()}});
                        return "ok " + j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
                    }});
    // every output: name, version, status
    dispatcher.add({"outputs", "outputs", Stage::Plugins, [&router](Arg) {
                        std::string out = "ok";
                        for (auto& row : router->rows())
                            out += (out == "ok" ? " " : " | ") + row.name + " " + row.version + " " + row.status;
                        return out;
                    }});
}

}  // namespace rty::app
