cmake_minimum_required(VERSION 3.22)

set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/components/base"
    "${CMAKE_CURRENT_LIST_DIR}/components/service"
    "${CMAKE_CURRENT_LIST_DIR}/components/logic")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(es3c28p)
