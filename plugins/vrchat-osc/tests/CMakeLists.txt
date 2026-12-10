# The chatbox plugin's own tests: what to send and when (chatbox.h), without VRChat or a socket.
rty_unit_test(chatbox)
target_sources(test_chatbox PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../chatbox.cpp)
