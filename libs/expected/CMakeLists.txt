cpp_utils_library(expected)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cpp_utils_expected INTERFACE -fno-exceptions -fno-rtti)
endif()
cpp_utils_add_test(expected tests/expected_tests.cpp)
cpp_utils_install(expected)
