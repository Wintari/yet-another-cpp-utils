cpp_utils_library(reflect)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cpp_utils_reflect INTERFACE -fno-exceptions)
endif()

cpp_utils_add_test(reflect tests/reflect_tests.cpp)
cpp_utils_install(reflect)
