cmake_minimum_required(VERSION 3.26)
project(cpp_utils VERSION 0.1.0 LANGUAGES CXX)

include(CTest)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cppUtils.cmake")

cpp_utils_declare_library(expected)
cpp_utils_declare_library(reflect)
cpp_utils_declare_library(staticHash)

cpp_utils_resolve()
cpp_utils_install_package()
