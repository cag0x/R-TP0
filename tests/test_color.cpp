// Unit test for rty::color: conversions and hex parsing.
#include "../src/color.h"
#include <cmath>
#include <cstdio>

using namespace rty::color;
static int g_fail = 0;

static void check(const char* name, bool ok) {
    std::printf("%s: %s\n", ok ? "pass" : "FAIL", name);
    if (!ok) g_fail = 1;
}

static bool near(double a, double b) { return std::fabs(a - b) < 1e-3; }

int main() {
    Hsv red = to_hsv({255, 0, 0, 255});
    check("red is hue 0, full saturation and value", near(red.h, 0) && near(red.s, 1) && near(red.v, 1));
    Hsv blue = to_hsv({0, 0, 255, 255});
    check("blue is hue 240", near(blue.h, 240));
    Hsl grey = to_hsl({128, 128, 128, 255});
    check("grey has no saturation, half lightness", near(grey.s, 0) && near(grey.l, 128 / 255.0));
    check("hsv(120, 1, 1) is green", from_hsv({120, 1, 1}, 255) == Rgba{0, 255, 0, 255});
    check("hsl(60, 1, 0.5) is yellow", from_hsl({60, 1, 0.5}, 255) == Rgba{255, 255, 0, 255});
    check("hue 360 wraps to red", from_hsv({360, 1, 1}, 255) == Rgba{255, 0, 0, 255});
    check("alpha passes through", from_hsv({0, 0, 1}, 77).a == 77);

    // Every 8-bit color survives a round trip through both spaces (stepped, to stay quick).
    bool hsv_ok = true, hsl_ok = true;
    for (int r = 0; r < 256; r += 5)
        for (int g = 0; g < 256; g += 5)
            for (int b = 0; b < 256; b += 5) {
                Rgba c{(uint8_t)r, (uint8_t)g, (uint8_t)b, 255};
                hsv_ok = hsv_ok && from_hsv(to_hsv(c), 255) == c;
                hsl_ok = hsl_ok && from_hsl(to_hsl(c), 255) == c;
            }
    check("rgb -> hsv -> rgb round trip", hsv_ok);
    check("rgb -> hsl -> rgb round trip", hsl_ok);

    Hsl l = to_hsl(Hsv{210, 0.5, 0.8});
    Hsv back = to_hsv(l);
    check("hsv -> hsl -> hsv is exact and keeps hue", near(back.h, 210) && near(back.s, 0.5) && near(back.v, 0.8));
    check("hsv(0,1,0.5) is hsl(0,1,0.25)", near(to_hsl(Hsv{0, 1, 0.5}).s, 1) && near(to_hsl(Hsv{0, 1, 0.5}).l, 0.25));
    check("hsl and hsv agree on the color", from_hsl(l, 255) == from_hsv(Hsv{210, 0.5, 0.8}, 255));

    Rgba c;
    check("parses #RRGGBBAA", parse("#1e90FF80", c) && c == Rgba{0x1E, 0x90, 0xFF, 0x80});
    check("#RRGGBB means opaque", parse("#1E90FF", c) && c.a == 255);
    check("formats as #RRGGBBAA", format({0x1E, 0x90, 0xFF, 0x80}) == "#1E90FF80");
    bool rejects = true;
    for (const char* bad : {"1E90FF", "#1E90F", "#1E90FFF", "#GG0000", "#12 456", "#+12345", "#-12345", "# 12345",
                            "#1E90FF8", "#1E90FF800", ""})
        rejects = rejects && !parse(bad, c);
    check("bad colors rejected", rejects);
    return g_fail;
}
