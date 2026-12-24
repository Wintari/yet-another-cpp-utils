cpp_utils_library(staticHash)

if(BUILD_TESTING)
    cpp_utils_add_test(staticHash tests/staticHashTests.cpp)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(cpp_utils_staticHash_tests PRIVATE -Werror=undefined-inline)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        file(GLOB staticHashCompileFailSources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/compileFail/*.cpp")
        foreach(staticHashCompileFailSource IN LISTS staticHashCompileFailSources)
            get_filename_component(staticHashCompileFailName "${staticHashCompileFailSource}" NAME_WE)
            if(staticHashCompileFailName MATCHES "^(boolKey|constKey|floatKey|pointerKey|signedKey|stringKey)$")
                set(staticHashCompileFailExpected "unsigned integer key type")
            elseif(staticHashCompileFailName MATCHES "^(duplicateKey|duplicateZeroKey)$")
                set(staticHashCompileFailExpected "keys must be distinct")
            elseif(staticHashCompileFailName STREQUAL "valueType")
                set(staticHashCompileFailExpected "values must be default-constructible")
            elseif(staticHashCompileFailName STREQUAL "tooManyKeys")
                set(staticHashCompileFailExpected "supports at most maxKeys entries")
            else()
                message(FATAL_ERROR "cpp_utils: no expected diagnostic for staticHash compile-fail source ${staticHashCompileFailSource}")
            endif()
            add_test(
                NAME "cpp_utils_staticHash_compileFail_${staticHashCompileFailName}"
                COMMAND "${CMAKE_COMMAND}"
                        "-DCOMPILER=${CMAKE_CXX_COMPILER}"
                        "-DINCLUDE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/include"
                        "-DEXPECT=${staticHashCompileFailExpected}"
                        "-DSOURCE=${staticHashCompileFailSource}"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runCompileFail.cmake"
            )
        endforeach()
    endif()
endif()

cpp_utils_install(staticHash)
