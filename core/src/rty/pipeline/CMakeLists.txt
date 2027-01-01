# rty_pipeline: the Listening settings and the offline runner, which r-tp0-bench and the app's detect use.
add_library(rty_pipeline STATIC
    listening.cpp
    offline.cpp
)
target_link_libraries(rty_pipeline PUBLIC rty_plugins)
