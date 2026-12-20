cmake_minimum_required(VERSION 3.26)
project(cpp_utils VERSION 0.1.0 LANGUAGES CXX)

include(CTest)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/CppUtils.cmake")
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/libraries.cmake")

cpp_utils_resolve()
cpp_utils_install_package()
