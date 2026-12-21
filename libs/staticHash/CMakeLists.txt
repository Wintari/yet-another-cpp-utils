set(CPP_UTILS_STATIC_HASH_MAX_KEYS 1024 CACHE STRING "Maximum number of entries supported by yautils::staticHash")
if(NOT CPP_UTILS_STATIC_HASH_MAX_KEYS MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "cpp_utils: CPP_UTILS_STATIC_HASH_MAX_KEYS must be a positive integer")
endif()

cpp_utils_library(staticHash)

target_compile_definitions(cpp_utils_staticHash INTERFACE
    "YAUTILS_STATIC_HASH_MAX_KEYS=${CPP_UTILS_STATIC_HASH_MAX_KEYS}")

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cpp_utils_staticHash INTERFACE -fno-exceptions -fno-rtti)
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(cpp_utils_staticHash INTERFACE -fconstexpr-steps=8000000)
endif()

if(BUILD_TESTING)
    cpp_utils_add_test(staticHash tests/staticHashTests.cpp)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(cpp_utils_staticHash_tests PRIVATE -Werror=undefined-inline)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        add_test(
            NAME "cpp_utils_staticHash_customLimit64"
            COMMAND "${CMAKE_COMMAND}"
                    "-DCOMPILER=${CMAKE_CXX_COMPILER}"
                    "-DINCLUDE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/include"
                    "-DVALID_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/customLimitValid.cpp"
                    "-DOVERFLOW_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/customLimitTooMany.cpp"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runCustomLimit.cmake"
        )
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        file(GLOB staticHashCompileFailSources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/compileFail/*.cpp")
        foreach(staticHashCompileFailSource IN LISTS staticHashCompileFailSources)
            get_filename_component(staticHashCompileFailName "${staticHashCompileFailSource}" NAME_WE)
            if(staticHashCompileFailName MATCHES "^(boolKey|constKey|floatKey|pointerKey|signedKey|stringKey)$")
                set(staticHashCompileFailExpected "unsigned integer key type")
            elseif(staticHashCompileFailName STREQUAL "duplicateKey")
                set(staticHashCompileFailExpected "keys must be distinct")
            elseif(staticHashCompileFailName STREQUAL "zeroKey")
                set(staticHashCompileFailExpected "keys must be positive")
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
                        "-DMAX_KEYS=${CPP_UTILS_STATIC_HASH_MAX_KEYS}"
                        "-DEXPECT=${staticHashCompileFailExpected}"
                        "-DSOURCE=${staticHashCompileFailSource}"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runCompileFail.cmake"
            )
        endforeach()
    endif()
endif()

cpp_utils_install(staticHash)
