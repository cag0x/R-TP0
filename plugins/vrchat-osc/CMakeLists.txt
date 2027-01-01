# The VRChat chatbox output plugin: what the subtitle shows, sent to VRChat's chatbox over OSC (UDP).
rty_add_plugin(vrchat-osc KIND output VERSION 1.0.0 LICENSE MIT
    DISPLAY_NAME "VRChat chatbox"
    DESCRIPTION "Shows subtitles above your avatar in VRChat. Everyone near you can read them."
    ICON E8BD
    SHIPPED
    SOURCES vrchat_osc.cpp chatbox.cpp
)
target_link_libraries(vrchat-osc PRIVATE ws2_32)

rty_plugin_tests()
