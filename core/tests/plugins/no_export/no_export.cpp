// A valid DLL that isn't a plugin: no rty_plugin_info export.
extern "C" __declspec(dllexport) int something_else() { return 42; }
