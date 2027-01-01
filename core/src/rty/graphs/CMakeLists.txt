# rty_graphs: what the graphs keep (Store) and how they are drawn (draw()), without a window (#22).
add_library(rty_graphs STATIC
    store.cpp
    plotter.cpp
)
target_link_libraries(rty_graphs PUBLIC rty_core)
