set(CPP_UTILS_REFLECT_MAX_FIELDS 64 CACHE STRING "Maximum number of fields supported by yautils::reflect")
if(NOT CPP_UTILS_REFLECT_MAX_FIELDS MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "cpp_utils: CPP_UTILS_REFLECT_MAX_FIELDS must be a positive integer")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generateFields.cmake")

set(reflectGeneratedIncludeDir "${CMAKE_CURRENT_BINARY_DIR}/generated/include")
set(reflectGeneratedFields "${reflectGeneratedIncludeDir}/yautils/detail/reflectFields.hpp")
file(MAKE_DIRECTORY "${reflectGeneratedIncludeDir}/yautils/detail")
execute_process(
    COMMAND "${CMAKE_COMMAND}"
            "-DOUTPUT=${reflectGeneratedFields}"
            "-DMAX_FIELDS=${CPP_UTILS_REFLECT_MAX_FIELDS}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generateFields.cmake"
    RESULT_VARIABLE reflectGenerateResult
)
if(NOT reflectGenerateResult EQUAL 0)
    message(FATAL_ERROR "cpp_utils: failed to generate reflectFields.hpp")
endif()

cpp_utils_library(reflect)

target_include_directories(cpp_utils_reflect INTERFACE
    $<BUILD_INTERFACE:${reflectGeneratedIncludeDir}>)
target_compile_definitions(cpp_utils_reflect INTERFACE
    "YAUTILS_REFLECT_MAX_FIELDS=${CPP_UTILS_REFLECT_MAX_FIELDS}")

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cpp_utils_reflect INTERFACE -fno-exceptions -fno-rtti)
endif()

if(BUILD_TESTING)
    cpp_utils_add_test(reflect tests/reflectTests.cpp)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(cpp_utils_reflect_tests PRIVATE -Werror=undefined-inline)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        file(GLOB reflectCompileFailSources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/compileFail/*.cpp")
        foreach(reflectCompileFailSource IN LISTS reflectCompileFailSources)
            get_filename_component(reflectCompileFailName "${reflectCompileFailSource}" NAME_WE)
            add_test(
                NAME "cpp_utils_reflect_compileFail_${reflectCompileFailName}"
                COMMAND "${CMAKE_COMMAND}"
                        "-DCOMPILER=${CMAKE_CXX_COMPILER}"
                        "-DINCLUDE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/include"
                        "-DGENERATED_INCLUDE_DIR=${reflectGeneratedIncludeDir}"
                        "-DMAX_FIELDS=${CPP_UTILS_REFLECT_MAX_FIELDS}"
                        "-DSOURCE=${reflectCompileFailSource}"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runCompileFail.cmake"
            )
        endforeach()
    endif()
endif()

cpp_utils_install(reflect)
install(FILES "${reflectGeneratedFields}"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/yautils/detail")
