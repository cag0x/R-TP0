/// @file
/// The voice detector plugin: VoiceDetector and its setting.
#include <string>
#include "detector.h"
#include "rty/plugins/plugin_api.h"

namespace {
/// The detector with its settings page.
class Plugin : public rty::silero::VoiceDetector {
public:
    /// Loads the model and registers the setting.
    /// @param host What the app offers the plugin.
    explicit Plugin(rty::plugins::Host& host) : VoiceDetector(host.log()) {
        using rty::plugins::Field;
        rty::plugins::SettingsPage page;
        page.title = "Voice model";
        Field sure{"sure", "How sure of a voice", Field::Type::Int, "50"};
        sure.min = 1, sure.max = 99, sure.unit = "%";
        sure.description = "Lower hears quieter voices, but may take some game sound for speech";
        page.fields = {sure};
        page.on_change = [this](const std::string&, const std::string& v) { set_sure(std::stoi(v)); };
        host.register_settings_page(page);
    }
};
}  // namespace

void* rty_plugin_create(rty::plugins::Host& host) { return static_cast<rty::audio::Detector*>(new Plugin(host)); }
void rty_plugin_destroy(void* object) { delete static_cast<rty::audio::Detector*>(object); }
