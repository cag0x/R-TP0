// Unit test for the transcriber's rules (transcript.h): cue timing and the file formats.
#include "../transcript.h"
#include "miniz.h"
#include "rty_test.h"

using namespace rty;
using rty::transcriber::Cue;
using rty::transcriber::Transcript;

static models::Result final_at(const std::string& text, int64_t start_ms, int64_t end_ms) {
    models::Result r;
    r.flags = models::RESULT_FINAL;
    r.text = text;
    r.start_ms = start_ms;
    r.end_ms = end_ms;
    return r;
}

static void test_first_cue_ends_when_it_arrives() {
    Transcript t;
    t.start(10000);
    TEST_ASSERT_TRUE(t.on_result(final_at("Hello.", 50000, 52000), 15000));  // 5 s into the recording, 2 s long
    TEST_ASSERT_EQUAL(3000, t.cues()[0].start_ms);
    TEST_ASSERT_EQUAL(5000, t.cues()[0].end_ms);
}
static void test_saving_that_starts_mid_sentence() {
    Transcript t;
    t.start(100000);
    t.on_result(final_at("One.", 50000, 56000), 101000);  // 6 s long, 5 of them before the start
    t.on_result(final_at("Two.", 57000, 59000), 104000);  // spoken 2 to 4 s into the recording
    TEST_ASSERT_EQUAL(0, t.cues()[0].start_ms);
    TEST_ASSERT_EQUAL(1000, t.cues()[0].end_ms);
    TEST_ASSERT_EQUAL(2000, t.cues()[1].start_ms);
    TEST_ASSERT_EQUAL(4000, t.cues()[1].end_ms);
    t.start(200000);
    t.on_result(final_at("A long one.", 0, 26000), 202000);  // the longest clip, nearly all of it before the start
    t.on_result(final_at("Next.", 27000, 29000), 205000);
    TEST_ASSERT_EQUAL(0, t.cues()[0].start_ms);
    TEST_ASSERT_EQUAL(2000, t.cues()[0].end_ms);
    TEST_ASSERT_EQUAL(3000, t.cues()[1].start_ms);
    TEST_ASSERT_EQUAL(5000, t.cues()[1].end_ms);
}
static void test_later_cues_keep_the_streams_spacing() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 1000, 2000), 3000);   // placed at 2000..3000
    t.on_result(final_at("Two.", 4000, 5000), 99999);  // the clock doesn't matter now: 5000..6000
    TEST_ASSERT_EQUAL(5000, t.cues()[1].start_ms);
    TEST_ASSERT_EQUAL(6000, t.cues()[1].end_ms);
}
static void test_overlapping_clips_dont_overlap_cues() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 0, 2000), 2000);
    t.on_result(final_at("Two.", 1500, 3000), 3000);  // starts with 500 ms of the previous clip
    TEST_ASSERT_EQUAL(2000, t.cues()[1].start_ms);
}
static void test_restarted_stream_is_placed_by_the_clock() {
    Transcript t;
    t.start(0);
    t.on_result(final_at("One.", 60000, 61000), 1000);
    t.on_result(final_at("Two.", 500, 1500), 20000);  // listening restarted: the stream counts from 0 again
    TEST_ASSERT_EQUAL(19000, t.cues()[1].start_ms);
}
static void test_only_final_text_counts() {
    Transcript t;
    t.start(0);
    models::Result partial = final_at("maybe", 0, 100);
    partial.flags = models::RESULT_PARTIAL;
    TEST_ASSERT_FALSE(t.on_result(partial, 100));
    TEST_ASSERT_FALSE(t.on_result(final_at("  ", 0, 100), 100));
    TEST_ASSERT_TRUE(t.on_result(final_at(" two\nlines ", 0, 100), 100));
    ASSERT_STR("two lines", t.cues()[0].text);
    t.start(200);  // a new recording starts empty
    TEST_ASSERT_EQUAL(0, t.cues().size());
}
static void test_formats() {
    std::vector<Cue> cues = {{0, 1500, "Hello."}, {3723004, 3724000, "a --> b"}};
    ASSERT_STR("01:02:03,004", transcriber::timestamp(3723004, ','));
    ASSERT_STR("1\n00:00:00,000 --> 00:00:01,500\nHello.\n\n2\n01:02:03,004 --> 01:02:04,000\na --> b\n\n",
               transcriber::srt(cues));
    ASSERT_STR("WEBVTT\n\n00:00:00.000 --> 00:00:01.500\nHello.\n\n01:02:03.004 --> 01:02:04.000\na -> b\n\n",
               transcriber::vtt(cues));
    ASSERT_STR("Hello.\na --> b\n", transcriber::text(cues));
}

static void test_jsonl() {
    std::vector<Cue> cues = {{0, 1500, "Say \"hi\".", "ja", 0.5f}, {2000, 2500, "No more."}};
    ASSERT_STR(
        "{\"confidence\":0.5,\"end_ms\":1500,\"language\":\"ja\",\"start_ms\":0,\"text\":\"Say \\\"hi\\\".\"}\n"
        "{\"end_ms\":2500,\"start_ms\":2000,\"text\":\"No more.\"}\n",
        transcriber::jsonl(cues));
}
static void test_ass() {
    std::string ass = transcriber::ass({{3723004, 3724000, "a {b}"}});
    TEST_ASSERT_TRUE(ass.rfind("[Script Info]\n", 0) == 0);
    TEST_ASSERT_TRUE(ass.find("\nDialogue: 0,1:02:03.00,1:02:04.00,Default,,0,0,0,,a (b)\n") != std::string::npos);
}
static void test_rst() {
    ASSERT_STR("T\n=\n\n``00:00:01`` a\\*b\\_c\n\n", transcriber::rst({{1500, 2000, "a*b_c"}}, "T"));
    ASSERT_STR("\u65e5\n===\n\n", transcriber::rst({}, "\u65e5"));  // a wide character: underline at least 2
}

static void test_docx() {
    std::string zip = transcriber::docx({{1500, 2000, "a < b & c"}}, "T");
    mz_zip_archive a{};
    TEST_ASSERT_TRUE(mz_zip_reader_init_mem(&a, zip.data(), zip.size(), 0));
    TEST_ASSERT_EQUAL(3, mz_zip_reader_get_num_files(&a));
    TEST_ASSERT_TRUE(mz_zip_reader_locate_file(&a, "[Content_Types].xml", nullptr, 0) >= 0);
    TEST_ASSERT_TRUE(mz_zip_reader_locate_file(&a, "_rels/.rels", nullptr, 0) >= 0);
    size_t size = 0;
    char* doc = (char*)mz_zip_reader_extract_file_to_heap(&a, "word/document.xml", &size, 0);
    TEST_ASSERT_NOT_NULL(doc);
    std::string xml(doc, size);
    mz_free(doc);
    mz_zip_reader_end(&a);
    TEST_ASSERT_TRUE(xml.find(">00:00:01 </w:t>") != std::string::npos);
    TEST_ASSERT_TRUE(xml.find(">a &lt; b &amp; c</w:t>") != std::string::npos);
}

static void test_text_template() {
    std::string error;
    ASSERT_STR("# T\n- 00:00:01,500 Hi. (ja)\n",
               transcriber::render_template({{1500, 2000, "Hi.", "ja"}}, "T",
                                            "# {{ title }}\n{% for c in cues %}- {{ c.start }} {{ c.text }} "
                                            "({{ c.language }})\n{% endfor %}",
                                            error));
    ASSERT_STR("", error);
    ASSERT_STR("", transcriber::render_template({}, "T", "{% for %}", error));
    TEST_ASSERT_TRUE(error.size() > 0);
    ASSERT_STR(".md", transcriber::template_extension("C:\\t\\notes.md.inja"));
    ASSERT_STR(".html", transcriber::template_extension("page.html"));
    ASSERT_STR(".txt", transcriber::template_extension("plain.j2"));
}

RTY_TESTS(RUN_TEST(test_first_cue_ends_when_it_arrives); RUN_TEST(test_saving_that_starts_mid_sentence);
          RUN_TEST(test_later_cues_keep_the_streams_spacing); RUN_TEST(test_overlapping_clips_dont_overlap_cues);
          RUN_TEST(test_restarted_stream_is_placed_by_the_clock); RUN_TEST(test_only_final_text_counts);
          RUN_TEST(test_formats); RUN_TEST(test_jsonl); RUN_TEST(test_ass); RUN_TEST(test_rst); RUN_TEST(test_docx);
          RUN_TEST(test_text_template);)
