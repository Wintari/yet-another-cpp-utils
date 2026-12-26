cmake_minimum_required(VERSION 3.26)
project(cppUtilsConsumer LANGUAGES CXX)

find_package(cpp_utils CONFIG REQUIRED)

enable_testing()
add_executable(cppUtilsConsumer main.cpp)
target_link_libraries(cppUtilsConsumer PRIVATE
    yautils::expected
    yautils::reflect
    yautils::staticHash
    yautils::intrusiveContainers
    yautils::intrusivePtr
    yautils::allocators
)
add_test(NAME cppUtilsConsumer COMMAND cppUtilsConsumer)