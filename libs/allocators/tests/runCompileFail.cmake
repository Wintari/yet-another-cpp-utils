if(NOT DEFINED COMPILER OR NOT DEFINED ALLOCATORS_INCLUDE_DIR OR
   NOT DEFINED INTRUSIVE_CONTAINERS_INCLUDE_DIR OR NOT DEFINED INTRUSIVE_PTR_INCLUDE_DIR OR
   NOT DEFINED EXPECT OR NOT DEFINED SOURCE)
    message(FATAL_ERROR "compile-fail test requires COMPILER, include directories, EXPECT and SOURCE")
endif()

execute_process(
    COMMAND "${COMPILER}" -std=c++20 -fno-exceptions -fno-rtti
            "-I${ALLOCATORS_INCLUDE_DIR}"
            "-I${INTRUSIVE_CONTAINERS_INCLUDE_DIR}"
            "-I${INTRUSIVE_PTR_INCLUDE_DIR}"
            -fsyntax-only "${SOURCE}"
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

if(NOT "${compile_output}${compile_error}" MATCHES "${EXPECT}")
    message(FATAL_ERROR "compile failed without the expected diagnostic \"${EXPECT}\": ${SOURCE}\n${compile_output}${compile_error}")
endif()
