# A plugin's whole build: its name, kind, version, license and sources. `make plugin <this folder>` builds it with
# R-TP0's toolchain and core into build/plugins (PLUGIN_OUT=<folder> for another).
rty_add_plugin(hello-world KIND output VERSION 1.0 LICENSE MIT
    DISPLAY_NAME "Hello world" DESCRIPTION "Logs a greeting with every sentence." SOURCES hello_world.cpp
)
