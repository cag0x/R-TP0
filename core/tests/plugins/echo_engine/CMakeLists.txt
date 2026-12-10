rty_add_plugin(echo-engine KIND engine VERSION 1.0 LICENSE MIT SOURCES echo_engine.cpp)
# The same engine, deliberately mis-stamped: the loader must reject each one.
foreach(broken magic abi compiler)
    rty_add_plugin(bad-${broken} KIND engine VERSION 1.0 LICENSE MIT TEST_BREAK ${broken} SOURCES echo_engine.cpp)
endforeach()
