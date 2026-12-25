if(NOT DEFINED COMPILER OR NOT DEFINED SOURCE)
    message(FATAL_ERROR "compile-fail test requires COMPILER and SOURCE")
endif()

set(compiler_args -std=c++20 -fno-exceptions -fno-rtti)
if(DEFINED INCLUDE_DIRS)
    foreach(include_dir IN LISTS INCLUDE_DIRS)
        list(APPEND compiler_args "-I${include_dir}")
    endforeach()
endif()
if(DEFINED COMPILE_DEFINITIONS)
    foreach(definition IN LISTS COMPILE_DEFINITIONS)
        list(APPEND compiler_args "-D${definition}")
    endforeach()
endif()

execute_process(
    COMMAND "${COMPILER}" ${compiler_args} -fsyntax-only "${SOURCE}"
    RESULT_VARIABLE compile_result
    OUTPUT_VARIABLE compile_output
    ERROR_VARIABLE compile_error
)

if(compile_result EQUAL 0)
    message(FATAL_ERROR "expected compilation failure: ${SOURCE}")
endif()

if(NOT "${compile_output}${compile_error}" MATCHES "static assertion failed")
    message(FATAL_ERROR "compile failed without a static_assert diagnostic: ${SOURCE}\n${compile_output}${compile_error}")
endif()

if(NOT "${EXPECT}" STREQUAL "")
    string(FIND "${compile_output}${compile_error}" "${EXPECT}" expected_position)
    if(expected_position EQUAL -1)
        message(FATAL_ERROR "compile failed without the expected diagnostic \"${EXPECT}\": ${SOURCE}\n${compile_output}${compile_error}")
    endif()
endif()
