cpp_utils_library(reflect)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cpp_utils_reflect INTERFACE -fno-exceptions -fno-rtti)
endif()

if(BUILD_TESTING)
    cpp_utils_add_test(reflect tests/reflect_tests.cpp)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(cpp_utils_reflect_tests PRIVATE -Werror=undefined-inline)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        file(GLOB reflect_compile_fail_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/compile_fail/*.cpp")
        foreach(reflect_compile_fail_source IN LISTS reflect_compile_fail_sources)
            get_filename_component(reflect_compile_fail_name "${reflect_compile_fail_source}" NAME_WE)
            add_test(
                NAME "cpp_utils_reflect_compile_fail_${reflect_compile_fail_name}"
                COMMAND "${CMAKE_COMMAND}"
                        "-DCOMPILER=${CMAKE_CXX_COMPILER}"
                        "-DINCLUDE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/include"
                        "-DSOURCE=${reflect_compile_fail_source}"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_compile_fail.cmake"
            )
        endforeach()
    endif()
endif()

cpp_utils_install(reflect)
