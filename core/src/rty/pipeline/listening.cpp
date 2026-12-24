/// @file
/// Implementation of rty/pipeline/listening.h.
/// @ingroup host
#include "rty/pipeline/listening.h"
#include <memory>
#include <string>
#include <utility>
#include "rty/core/lang.h"
#include "rty/core/utf8.h"

namespace rty::pipeline {

plugins::SettingsPage listening_page(std::function<void(const audio::CfarConfig&)> on_config, bool voice_model) {
    using F = plugins::Field;
    audio::CfarConfig d;  // defaults
    auto num = [](const char* key, const char* label, int value, int min, int max, const char* unit, const char* group,
                  const char* description) {
        // Without a group: the page's own part, shown (greta, D7); the groups are advanced.
        F f{key, label, F::Type::Int, std::to_string(value), min, max, {}, *group != '\0', description, group};
        f.unit = unit;
        return f;
    };
    const char* const clips = "Clips";
    plugins::SettingsPage page;
    page.title = "Listening";
    F method{"method", "How the background level is measured", F::Type::Choice,  "OS", 0, 0, {"CA", "GO", "SO", "OS"},
             true,     "Sorted copes best with music",         "Loudness (CFAR)"};
    method.choice_labels = {
        narrow(lang::text("listening.method_average")), narrow(lang::text("listening.method_louder")),
        narrow(lang::text("listening.method_quieter")), narrow(lang::text("listening.method_sorted"))};
    // Without the voice model's plugin it isn't offered: a saved "voice" then falls back to the default, loudness.
    F find{"find",  // not shown
           narrow(lang::text("listening.find")),
           F::Type::Choice,
           voice_model ? "voice" : "loudness",  // not shown
           0,
           0,
           {"loudness"},  // not shown
           false,
           narrow(lang::text(voice_model ? "listening.find_note" : "listening.find_note_loudness")),
           ""};
    find.choice_labels = {narrow(lang::text("listening.find_loudness"))};
    if (voice_model) {
        find.choices.insert(find.choices.begin(), "voice");  // not shown
        find.choice_labels.insert(find.choice_labels.begin(), narrow(lang::text("listening.find_voice")));
    }
    F filter{"band_filter",
             "Voice filter",
             F::Type::Bool,
             "true",
             0,
             0,
             {},
             false,
             "Ignores rumble and hiss outside the voice range",
             ""};
    page.fields = {
        find,
        num("min_level_db", "Ignore sound quieter than", d.min_level_db, -100, 0, "dB", "",
            "0 dB is the loudest sound there can be; -50 dB is very quiet"),
        filter,
        num("max_ms", "Longest clip", d.max_ms, 500, 30000, "ms", clips, "Speech longer than this is cut into parts"),
        num("min_speech_ms", "Shortest speech", d.min_speech_ms, 0, 5000, "ms", clips,
            "Shorter sounds are dropped as noise"),
        num("backlog_ms", "Before speech", d.backlog_ms, 0, 5000, "ms", clips, "Sound kept before speech starts"),
        num("post_ms", "After speech", d.post_ms, 0, 5000, "ms", clips, "Sound kept after speech ends"),
        num("overlap_ms", "Overlap between clips", d.overlap_ms, 0, 3000, "ms", clips,
            "So a word split between two clips isn't lost"),
        num("min_clip_ms", "Pad short clips to", d.min_clip_ms, 0, 30000, "ms", clips,
            "Clips shorter than this get the sound just before them added, which helps the model; 0 turns it off"),
        num("update_ms", narrow(lang::text("listening.update")).c_str(), d.update_ms, 0, 10000, "ms", clips,
            narrow(lang::text("listening.update_about")).c_str()),
        method,
        num("cell_ms", "Step length", d.cell_ms, 5, 100, "ms", clips, "The time each step of finding speech covers"),
        num("reference_cells", "Steps that set the background", d.reference_cells, 1, 200, "", "Loudness (CFAR)",
            "How many steps on each side are measured for the background level"),
        num("guard_cells", "Steps left out around it", d.guard_cells, 0, 50, "", "Loudness (CFAR)",
            "Steps right beside the one being judged, which don't count toward the background level"),
        num("pfa_exponent", "How rarely noise passes as speech", d.pfa_exponent, 1, 12, "", "Loudness (CFAR)",
            "Higher lets less noise through as speech, but may miss quiet voices"),
        num("os_rank_percent", "Which sorted step sets the background", d.os_rank_percent, 1, 100, "%",
            "Loudness (CFAR)", "With Sorted: how many of the steps are quieter than the one that sets the level"),
        num("lookahead_ms", "Look-ahead", d.lookahead_ms, 0, 2000, "ms", "Loudness (CFAR)",
            "How far ahead it listens: the delay before text appears"),
    };
    auto config = std::make_shared<audio::CfarConfig>();
    page.on_change = [config, on_config](const std::string& key, const std::string& value) {
        auto& c = *config;
        if (key == "method")
            c.method = value == "CA"   ? audio::CfarConfig::Method::CA
                       : value == "GO" ? audio::CfarConfig::Method::GO
                       : value == "SO" ? audio::CfarConfig::Method::SO
                                       : audio::CfarConfig::Method::OS;
        else if (key == "find")
            c.by_voice = value == "voice";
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
                                    {"min_clip_ms", &c.min_clip_ms},
                                    {"update_ms", &c.update_ms}})
                if (key == k) *field = v;
        }
        on_config(c);
    };
    return page;
}

}  // namespace rty::pipeline
