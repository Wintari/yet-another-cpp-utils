cpp_utils_library(staticHash)

if(BUILD_TESTING)
    cpp_utils_add_test(staticHash tests/staticHashTests.cpp)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(cpp_utils_staticHash_tests PRIVATE -Werror=undefined-inline)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        cpp_utils_add_compile_fail_tests(staticHash
            EXPECTED
                boolKey "unsigned integer key type"
                constKey "unsigned integer key type"
                floatKey "unsigned integer key type"
                pointerKey "unsigned integer key type"
                signedKey "unsigned integer key type"
                stringKey "unsigned integer key type"
                duplicateKey "keys must be distinct"
                duplicateZeroKey "keys must be distinct"
                tooManyKeys "supports at most maxKeys entries"
        )
    endif()
endif()

cpp_utils_install(staticHash)
