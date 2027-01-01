// Unit test for the translation stage (#87): order, context, what it leaves alone, and a translator that fails.
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include "rty/pipeline/translation.h"
#include "rty_test.h"

using namespace rty;
using models::RESULT_CLEAR;
using models::RESULT_FINAL;
using models::RESULT_PARTIAL;
using models::Translation;
using models::TranslationStatus;
using State = pipeline::Translation::State;

/// Answers "[<target>] <text> (<n> before)", or what it's told to; can be held, to pile up work.
struct FakeTranslator : models::Translator {
    bool loads = true;
    TranslationStatus answer = TranslationStatus::Ok;
    std::atomic<int> calls{0};
    std::atomic<bool> hold{false};
    std::vector<std::string> befores;  // the context each call got, joined
    bool load(const std::wstring&) override { return loads; }
    Translation translate(const models::TranslationRequest& r) override {
        while (hold) std::this_thread::yield();
        ++calls;
        std::string b;
        for (auto& t : r.before) b += t.text + "=" + t.translation + ";";
        befores.push_back(b);
        if (answer != TranslationStatus::Ok) return {answer, "", "no key"};
        return {TranslationStatus::Ok, "[" + r.target + "] " + r.text, ""};
    }
};

/// What the stage passed on, in order; waits for it without fixed sleeps.
struct Sink {
    std::mutex m;
    std::condition_variable cv;
    std::vector<models::Result> got;
    void operator()(models::Result r) {
        std::lock_guard<std::mutex> lock(m);
        got.push_back(std::move(r));
        cv.notify_all();
    }
    bool wait(size_t n) {
        std::unique_lock<std::mutex> lock(m);
        return cv.wait_for(lock, std::chrono::seconds(5), [&] { return got.size() >= n; });
    }
};

static models::Result res(uint32_t flags, const std::string& text, const std::string& language = "tr") {
    models::Result r;
    r.text = text;
    r.flags = flags;
    r.language = language;
    r.start_ms = 100;
    r.end_ms = 900;
    return r;
}

/// Waits until the stage has loaded (or failed to).
static void wait_loaded(pipeline::Translation& t) {
    for (int i = 0; i < 500 && t.status().state == State::Loading; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
}

static void test_off_takes_nothing() {
    Sink sink;
    pipeline::Translation t(logging::Logger("Test"), [&](models::Result r) { sink(std::move(r)); });
    TEST_ASSERT_FALSE(t.take(res(RESULT_FINAL, "merhaba")));
    FakeTranslator f;
    t.use(&f, "", L"");  // no language: off
    TEST_ASSERT_FALSE(t.take(res(RESULT_FINAL, "merhaba")));
    ASSERT_STR("off", pipeline::Translation::state_name(t.status().state));
}

static void test_translates_finals_in_order() {
    Sink sink;
    FakeTranslator f;
    pipeline::Translation t(logging::Logger("Test"), [&](models::Result r) { sink(std::move(r)); });
    t.use(&f, "de", L"");
    TEST_ASSERT_TRUE(t.take(res(RESULT_PARTIAL, "mer")));
    TEST_ASSERT_TRUE(t.take(res(RESULT_FINAL, "merhaba")));
    TEST_ASSERT_TRUE(t.take(res(RESULT_FINAL, "hallo", "de")));  // already in the language wanted
    TEST_ASSERT_TRUE(t.take(res(RESULT_FINAL, "")));
    TEST_ASSERT_TRUE(sink.wait(4));
    ASSERT_STR("mer", sink.got[0].text);  // provisional words go on as they are
    ASSERT_STR("", sink.got[0].original);
    ASSERT_STR("[de] merhaba", sink.got[1].text);
    ASSERT_STR("merhaba", sink.got[1].original);
    ASSERT_STR("tr", sink.got[1].language);  // the clip's own: times, flags and language stay
    TEST_ASSERT_EQUAL(RESULT_FINAL, sink.got[1].flags);
    TEST_ASSERT_EQUAL(100, sink.got[1].start_ms);
    TEST_ASSERT_EQUAL(900, sink.got[1].end_ms);
    ASSERT_STR("hallo", sink.got[2].text);
    ASSERT_STR("", sink.got[2].original);
    TEST_ASSERT_EQUAL(1, f.calls.load());
    auto s = t.status();
    ASSERT_STR("ready", pipeline::Translation::state_name(s.state));
    TEST_ASSERT_EQUAL(1, s.translated);
    ASSERT_STR("de", s.target);
}

static void test_context_is_kept_and_reset() {
    Sink sink;
    FakeTranslator f;
    pipeline::Translation t(logging::Logger("Test"), [&](models::Result r) { sink(std::move(r)); });
    t.use(&f, "en", L"");
    for (const char* s : {"bir", "iki", "üç", "dört", "beş"}) t.take(res(RESULT_FINAL, s));
    t.take(res(RESULT_CLEAR, ""));
    t.take(res(RESULT_FINAL, "altı"));
    TEST_ASSERT_TRUE(sink.wait(7));
    TEST_ASSERT_EQUAL(6, f.befores.size());
    ASSERT_STR("", f.befores[0]);
    ASSERT_STR("bir=[en] bir;", f.befores[1]);
    ASSERT_STR("iki=[en] iki;üç=[en] üç;dört=[en] dört;", f.befores[4]);  // the last CONTEXT only
    ASSERT_STR("", f.befores[5]);                                         // a new talk after the clear
}

static void test_newer_provisional_replaces_one_waiting() {
    Sink sink;
    FakeTranslator f;
    pipeline::Translation t(logging::Logger("Test"), [&](models::Result r) { sink(std::move(r)); });
    t.use(&f, "en", L"");
    wait_loaded(t);
    f.hold = true;  // the first sentence takes long: the rest waits
    t.take(res(RESULT_FINAL, "bir"));
    t.take(res(RESULT_PARTIAL, "i"));
    t.take(res(RESULT_PARTIAL, "iki"));
    t.take(res(RESULT_FINAL, "iki"));
    f.hold = false;
    TEST_ASSERT_TRUE(sink.wait(3));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));  // nothing more comes
    TEST_ASSERT_EQUAL(3, sink.got.size());
    ASSERT_STR("[en] bir", sink.got[0].text);
    ASSERT_STR("iki", sink.got[1].text);  // "i" was replaced while waiting
    ASSERT_STR("[en] iki", sink.got[2].text);
}

static void test_failures_pass_the_words_on() {
    Sink sink;
    FakeTranslator f;
    f.answer = TranslationStatus::Failed;
    pipeline::Translation t(logging::Logger("Test"), [&](models::Result r) { sink(std::move(r)); });
    t.use(&f, "en", L"");
    t.take(res(RESULT_FINAL, "bir"));
    TEST_ASSERT_TRUE(sink.wait(1));
    ASSERT_STR("bir", sink.got[0].text);
    TEST_ASSERT_EQUAL(1, t.status().failed);
    ASSERT_STR("ready", pipeline::Translation::state_name(t.status().state));  // the next one may work
    f.answer = TranslationStatus::NeedsAuthorization;
    t.take(res(RESULT_FINAL, "iki"));
    t.take(res(RESULT_FINAL, "üç"));
    TEST_ASSERT_TRUE(sink.wait(3));
    ASSERT_STR("üç", sink.got[2].text);
    auto s = t.status();
    ASSERT_STR("needs-authorization", pipeline::Translation::state_name(s.state));
    ASSERT_STR("no key", s.why);
    TEST_ASSERT_EQUAL(2, f.calls.load());  // not asked again once it needs a key
}

static void test_load_failure() {
    Sink sink;
    FakeTranslator f;
    f.loads = false;
    pipeline::Translation t(logging::Logger("Test"), [&](models::Result r) { sink(std::move(r)); });
    t.use(&f, "en", L"");
    t.take(res(RESULT_FINAL, "bir"));
    TEST_ASSERT_TRUE(sink.wait(1));
    ASSERT_STR("bir", sink.got[0].text);
    ASSERT_STR("load-failed", pipeline::Translation::state_name(t.status().state));
    TEST_ASSERT_EQUAL(0, f.calls.load());
}

RTY_TESTS(logging::set_level(logging::Level::Off); RUN_TEST(test_off_takes_nothing);
          RUN_TEST(test_translates_finals_in_order); RUN_TEST(test_context_is_kept_and_reset);
          RUN_TEST(test_newer_provisional_replaces_one_waiting); RUN_TEST(test_failures_pass_the_words_on);
          RUN_TEST(test_load_failure);)
