# Builds one plugin folder on its own, with this repo's toolchain and core: used by build-plugin.sh.
cmake_minimum_required(VERSION 3.21)
project(rty-plugin LANGUAGES CXX)
include(${CMAKE_CURRENT_LIST_DIR}/../RtyPlugin.cmake)
add_subdirectory(${RTY_PLUGIN_DIR} plugin)
