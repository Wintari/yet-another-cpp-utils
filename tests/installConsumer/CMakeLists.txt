cmake_minimum_required(VERSION 3.26)
project(cppUtilsConsumer LANGUAGES CXX)

find_package(cpp_utils CONFIG REQUIRED)

enable_testing()
add_executable(cppUtilsConsumer main.cpp)
target_link_libraries(cppUtilsConsumer PRIVATE
    cpp_utils::expected
    cpp_utils::reflect
    cpp_utils::staticHash
    cpp_utils::intrusiveContainers
    cpp_utils::intrusivePtr
    cpp_utils::allocators
)
add_test(NAME cppUtilsConsumer COMMAND cppUtilsConsumer)
