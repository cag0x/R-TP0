// The main() of every app test program (rty_unit_test() adds it to those labelled app): runs the tests that
// RTY_APP_TEST registered, or with -n the one named.
#include "app_test.h"

void setUp(void) {}
void tearDown(void) { app_test::stop_app(); }

int main(int argc, char** argv) {
    if (UnityParseOptions(argc, argv) != 0) return 2;
    UNITY_BEGIN();
    for (auto& t : app_test::tests()) {
        Unity.TestFile = t.file;
        Unity.CurrentTestName = t.name;
        if (UnityTestMatches()) UnityDefaultTestRun(t.run, t.name, t.line);
    }
    return UNITY_END();
}
