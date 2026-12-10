# The VRChat chatbox output plugin: what the subtitle shows, sent to VRChat's chatbox over OSC (UDP).
rty_add_plugin(vrchat-osc KIND output VERSION 1.0.0 LICENSE MIT SOURCES vrchat_osc.cpp chatbox.cpp)
target_link_libraries(vrchat-osc PRIVATE ws2_32)

# Its own tests, in the main build only (`make plugin <path>` builds a plugin without the test helpers).
if(COMMAND rty_unit_test)
    add_subdirectory(tests)
endif()
