// Unit test for the subtitle text rules and the output router.
#include <cstdio>
#include "outputs/on_screen.h"
#include "outputs/router.h"

using namespace rty;
using namespace rty::models;
static int g_fail = 0;

static void check(const char* name, bool ok) {
    std::printf("%s: %s\n", ok ? "pass" : "FAIL", name);
    if (!ok) g_fail = 1;
}

static Result res(uint32_t flags, const std::string& text) {
    Result r;
    r.flags = flags;
    r.text = text;
    return r;
}

struct FakeOutput : outputs::Output {
    bool can_start = true;
    int starts = 0, stops = 0;
    std::vector<std::string> got;
    bool start() override { return ++starts, can_start; }
    void on_result(const Result& r) override { got.push_back(r.text); }
    void stop() override { ++stops; }
};

int main() {
    outputs::SubtitleText t(2);
    t.apply(res(RESULT_PARTIAL, "hel"));
    check("partial shows", t.text() == "hel");
    t.apply(res(RESULT_PARTIAL, "hello wor"));
    check("partial replaces partial", t.text() == "hello wor");
    outputs::SubtitleText lines(3);
    lines.apply(res(RESULT_FINAL, "Done. Still"));
    lines.apply(res(RESULT_PARTIAL, "going"));
    check("a partial continues an open sentence on its line", lines.text() == "Done.\nStill going");
    lines.apply(res(RESULT_FINAL, "going."));
    lines.apply(res(RESULT_PARTIAL, "Next"));
    check("after a full stop, a partial starts a line", lines.text() == "Done.\nStill going.\nNext");
    t.apply(res(RESULT_FINAL, "Hello world."));
    check("final commits", t.text() == "Hello world.");
    t.apply(res(RESULT_FINAL, "How are you? Fine."));
    check("keeps the newest 2 whole sentences", t.text() == "How are you?\nFine.");

    outputs::SubtitleText open(2);
    open.apply(res(RESULT_FINAL, "And so my fellow"));
    open.apply(res(RESULT_FINAL, "Americans. Ask not"));
    check("an open sentence is continued by the next clip", open.text() == "And so my fellow Americans.\nAsk not");
    open.apply(res(RESULT_FINAL, "what your country can do for you."));
    check("dropped whole: the oldest sentence, never part of one",
          open.text() == "And so my fellow Americans.\nAsk not what your country can do for you.");
    open.apply(res(RESULT_FINAL, "Thanks!"));
    check("one sentence in, the oldest out", open.text() == "Ask not what your country can do for you.\nThanks!");

    outputs::SubtitleText one(1);
    std::string long_sentence(300, 'a');
    one.apply(res(RESULT_FINAL, long_sentence + "."));
    check("a long sentence stays whole", one.text() == long_sentence + ".");
    one.apply(res(RESULT_FINAL, "It costs 3.5 dollars, e.g.x today."));
    check("3.5 and e.g.x aren't sentence ends", one.text() == "It costs 3.5 dollars, e.g.x today.");
    one.apply(res(RESULT_FINAL, "Wait\xE2\x80\xA6 what?!"));
    check("\xE2\x80\xA6 and ?! end sentences", one.text() == "what?!");

    outputs::SubtitleText p(3);
    p.apply(res(RESULT_FINAL, "One."));
    p.apply(res(RESULT_FINAL | RESULT_NEW_PARAGRAPH, "Two."));
    check("new paragraph", p.text() == "One.\nTwo.");
    check("drop_oldest removes a sentence", p.drop_oldest() && p.text() == "Two.");
    check("drop_oldest to empty", p.drop_oldest() && p.text().empty() && !p.drop_oldest());
    check("no change reported", !p.apply(res(RESULT_PARTIAL, "")));
    p.apply(res(RESULT_FINAL, "x."));
    p.apply(res(RESULT_CLEAR, ""));
    check("clear", p.text().empty());
    p.apply(res(0, "no flags"));
    check("no flags = final", p.text() == "no flags");

    // Linger: with no new text, one sentence goes per linger time.
    render::Style style;
    style.sentences = 2;
    style.linger_ms = 3000;
    int64_t now = 0;
    std::string shown;
    outputs::OnScreenOutput screen([&](const std::string& s) { shown = s; }, [](bool) {}, style, [&] { return now; });
    screen.on_result(res(RESULT_FINAL, "First. Second."));
    now = 2999;
    screen.tick();
    check("still there before the linger time", shown == "First.\nSecond.");
    now = 3000;
    screen.tick();
    check("oldest sentence goes after linger_ms", shown == "Second.");
    now = 4000;
    screen.tick();
    check("the next one waits its own linger time", shown == "Second.");
    now = 6000;
    screen.tick();
    check("then it goes too", shown.empty());
    style.linger_ms = 0;
    screen.on_result(res(RESULT_FINAL, "Stays."));
    now = 100000;
    screen.tick();
    check("linger 0: never times out", shown == "Stays.");

    logging::set_level(logging::Level::Off);
    outputs::Router router(logging::Logger("Test"));
    FakeOutput a, b;
    b.can_start = false;
    router.add("a", "1", &a);
    router.add("b", "1", &b);
    router.send(res(RESULT_FINAL, "nobody"));
    check("outputs start off", a.got.empty() && a.starts == 0);
    check("enable a", router.set_enabled("a", true) && router.find("a")->status == "running");
    check("enable twice starts once", router.set_enabled("a", true) && a.starts == 1);
    check("b can't start", !router.set_enabled("b", true) && !router.find("b")->running &&
                               router.find("b")->status == "couldn't start, see the log");
    check("unknown output", !router.set_enabled("c", true));
    router.send(res(RESULT_FINAL, "x"));
    check("only running outputs get results", a.got.size() == 1 && b.got.empty());
    router.stop_all();
    check("stop_all stops running ones only", a.stops == 1 && b.stops == 0 && router.find("a")->status == "off");
    return g_fail;
}
