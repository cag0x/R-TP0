# rty_plugins: loading plugin DLLs, their settings fields, the model catalog.
add_library(rty_plugins STATIC
    loader.cpp
    fields.cpp
    catalog.cpp
)
target_link_libraries(rty_plugins PUBLIC rty_core)
