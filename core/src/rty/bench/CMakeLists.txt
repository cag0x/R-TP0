# rty_bench: what r-tp0-bench.exe adds to the pipeline (the text model's prompt), as a library for its tests.
add_library(rty_bench STATIC
    prompt.cpp
)
target_link_libraries(rty_bench PUBLIC rty_pipeline)
