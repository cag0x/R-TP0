/// @file
/// Implementation of rty/core/place.h.
/// @ingroup core_render
#include "rty/core/place.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace rty::place {

/// The main screen.
/// @param screens The screens there are, at least one.
/// @return The primary one; the first if none is marked.
static const Screen& primary(const std::vector<Screen>& screens) {
    auto it = std::find_if(screens.begin(), screens.end(), [](const Screen& s) { return s.primary; });
    return it == screens.end() ? screens.front() : *it;
}

const Screen& screen_of(const std::vector<Screen>& screens, const Rect& r) {
    long long x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2;
    auto distance = [&](const Screen& s) {  // squared, to the screen's nearest pixel; 0: on it
        long long dx = x - std::clamp<long long>(x, s.area.left, std::max(s.area.left, s.area.right - 1));
        long long dy = y - std::clamp<long long>(y, s.area.top, std::max(s.area.top, s.area.bottom - 1));
        return dx * dx + dy * dy;
    };
    return *std::min_element(screens.begin(), screens.end(),
                             [&](const Screen& a, const Screen& b) { return distance(a) < distance(b); });
}

Snap anchors_of(const Rect& r, const Rect& screen, int reach) {
    auto lines = anchors::lines(screen.width(), screen.height());
    return {anchors::nearest(r.left, r.width(), screen.left, screen.width(), lines.x, reach),
            anchors::nearest(r.top, r.height(), screen.top, screen.height(), lines.y, reach)};
}

Rect first(const std::vector<Screen>& screens, int height) {
    const Rect& s = primary(screens).area;
    int w = s.width() * 6 / 10, x = s.left + (s.width() - w) / 2, y = s.top + s.height() * 3 / 4;
    return {x, y, x + w, y + height};
}

Rect load(const settings::Store& settings, const std::vector<Screen>& screens, int min_width, int height,
          const logging::Logger& log) {
    Rect fallback = first(screens, height);
    int v[3];
    const char* keys[] = {"x", "y", "width"};
    for (int i = 0; i < 3; ++i) {
        std::string t = settings.get("subtitle", keys[i], "");
        char* end = nullptr;
        v[i] = (int)std::strtol(t.c_str(), &end, 10);
        if (t.empty() || *end) return fallback;
    }
    std::string ax = settings.get("subtitle", "anchor_x", ""), ay = settings.get("subtitle", "anchor_y", "");
    if (!ax.empty() || !ay.empty()) {
        std::string name = settings.get("subtitle", "monitor", "");
        auto named = std::find_if(screens.begin(), screens.end(), [&](const Screen& s) { return s.name == name; });
        const Rect& m = (named == screens.end() ? primary(screens) : *named).area;
        double line;
        int offset;
        if (anchors::parse(ax, line, offset)) v[0] = anchors::pixel(line, m.left, m.width()) + offset;
        if (anchors::parse(ay, line, offset)) v[1] = anchors::pixel(line, m.top, m.height()) + offset;
    }
    Rect saved{v[0], v[1], v[0] + v[2], v[1] + height};
    bool on_a_screen = std::any_of(screens.begin(), screens.end(), [&](const Screen& s) {
        return saved.left < s.area.right && saved.right > s.area.left && saved.top < s.area.bottom &&
               saved.bottom > s.area.top;
    });
    if (v[2] >= min_width && on_a_screen) return saved;
    LOG_WARN(log, "saved subtitle place %d,%d width %d is off every screen: back to the default", v[0], v[1], v[2]);
    return fallback;
}

void save(settings::Store& settings, const std::vector<Screen>& screens, const Rect& r, const logging::Logger& log) {
    settings.set("subtitle", "x", std::to_string(r.left));
    settings.set("subtitle", "y", std::to_string(r.top));
    settings.set("subtitle", "width", std::to_string(r.width()));
    const Screen& screen = screen_of(screens, r);  // an axis on a line keeps its place from the line
    const Rect& m = screen.area;
    Snap s = anchors_of(r, m, 0);
    std::string ax =
        s.x.set ? anchors::format(s.x.line, r.left - anchors::pixel(s.x.line, m.left, m.width())) : std::string();
    std::string ay =
        s.y.set ? anchors::format(s.y.line, r.top - anchors::pixel(s.y.line, m.top, m.height())) : std::string();
    settings.set("subtitle", "anchor_x", ax);
    settings.set("subtitle", "anchor_y", ay);
    settings.set("subtitle", "monitor", screen.name);
    settings.set("subtitle", "units", "screen");  // real pixels: see migrate()
    LOG_INFO(log, "subtitle placed at %d,%d, width %d, anchors x '%s' y '%s'", r.left, r.top, r.width(), ax.c_str(),
             ay.c_str());
}

void migrate(settings::Store& settings, double scale, const logging::Logger& log) {
    if (!settings.has("subtitle", "x") || settings.get("subtitle", "units", "") == "screen") return;
    for (const char* key : {"x", "y", "width"}) {
        long v = std::strtol(settings.get("subtitle", key, "0").c_str(), nullptr, 10);
        settings.set("subtitle", key, std::to_string(std::lround(v * scale)));
    }
    for (const char* key : {"anchor_x", "anchor_y"}) {
        double line;
        int offset;
        if (anchors::parse(settings.get("subtitle", key, ""), line, offset))
            settings.set("subtitle", key, anchors::format(line, (int)std::lround(offset * scale)));
    }
    settings.set("subtitle", "units", "screen");
    LOG_INFO(log, "the saved subtitle place was scaled by %.2f to real pixels", scale);
}

}  // namespace rty::place
