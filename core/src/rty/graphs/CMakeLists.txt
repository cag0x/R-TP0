# rty_graphs: what the graphs keep (Store) and how they are drawn (draw()), without a window (#22).
add_library(rty_graphs STATIC
    store.cpp
    plotter.cpp
)
target_link_libraries(rty_graphs PUBLIC rty_core)
# GCC 14 at -O2 sees a vector's copy of one Pixel as out of bounds (Canvas::stretch): a false warning.
set_source_files_properties(plotter.cpp PROPERTIES COMPILE_OPTIONS "-Wno-array-bounds;-Wno-stringop-overflow")
