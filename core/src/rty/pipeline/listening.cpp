/// @file
/// Implementation of rty/pipeline/listening.h.
/// @ingroup host
#include "rty/pipeline/listening.h"
#include <memory>
#include <string>
#include <utility>

namespace rty::pipeline {

plugins::SettingsPage listening_page(std::function<void(const audio::CfarConfig&)> on_config) {
    using F = plugins::Field;
    audio::CfarConfig d;  // defaults
    auto num = [](const char* key, const char* label, int value, int min, int max) {
        return F{key, label, F::Type::Int, std::to_string(value), min, max};
    };
    plugins::SettingsPage page;
    page.title = "Listening";
    F method{"method", "CFAR method", F::Type::Choice, "OS", 0, 0, {"CA", "GO", "SO", "OS"}};
    page.fields = {
        method,
        num("cell_ms", "Cell width (ms)", d.cell_ms, 5, 100),
        num("reference_cells", "Reference cells (x2, both sides)", d.reference_cells, 1, 200),
        num("lookahead_ms", "Look-ahead (ms): the delay", d.lookahead_ms, 0, 2000),
        num("guard_cells", "Guard cells per side", d.guard_cells, 0, 50),
        num("pfa_exponent", "Pfa = 10^-x, x", d.pfa_exponent, 1, 12),
        num("os_rank_percent", "OS rank (%)", d.os_rank_percent, 1, 100),
        num("min_level_db", "Minimum level (dBFS)", d.min_level_db, -100, 0),
        F{"band_filter", "Voice band filter", F::Type::Bool, "true"},
        num("backlog_ms", "Backlog (ms)", d.backlog_ms, 0, 5000),
        num("post_ms", "Post-recording (ms)", d.post_ms, 0, 5000),
        num("max_ms", "Longest clip (ms)", d.max_ms, 500, 30000),
        num("min_speech_ms", "Shortest speech (ms)", d.min_speech_ms, 0, 5000),
        num("overlap_ms", "Overlap between clips (ms)", d.overlap_ms, 0, 3000),
        num("min_clip_ms", "Shortest clip, earlier audio added (ms)", d.min_clip_ms, 0, 30000),
    };
    for (auto& f : page.fields) f.advanced = true;  // all of it is the detector's tuning
    auto config = std::make_shared<audio::CfarConfig>();
    page.on_change = [config, on_config](const std::string& key, const std::string& value) {
        auto& c = *config;
        if (key == "method")
            c.method = value == "CA"   ? audio::CfarConfig::Method::CA
                       : value == "GO" ? audio::CfarConfig::Method::GO
                       : value == "SO" ? audio::CfarConfig::Method::SO
                                       : audio::CfarConfig::Method::OS;
        else if (key == "band_filter")
            c.band_filter = value == "true";
        else {
            int v = std::stoi(value);  // the page only passes valid numbers
            for (auto [k, field] : {std::pair{"cell_ms", &c.cell_ms},
                                    {"reference_cells", &c.reference_cells},
                                    {"lookahead_ms", &c.lookahead_ms},
                                    {"guard_cells", &c.guard_cells},
                                    {"pfa_exponent", &c.pfa_exponent},
                                    {"os_rank_percent", &c.os_rank_percent},
                                    {"min_level_db", &c.min_level_db},
                                    {"backlog_ms", &c.backlog_ms},
                                    {"post_ms", &c.post_ms},
                                    {"max_ms", &c.max_ms},
                                    {"min_speech_ms", &c.min_speech_ms},
                                    {"overlap_ms", &c.overlap_ms},
                                    {"min_clip_ms", &c.min_clip_ms}})
                if (key == k) *field = v;
        }
        on_config(c);
    };
    return page;
}

}  // namespace rty::pipeline
