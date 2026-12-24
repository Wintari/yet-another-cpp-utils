if(NOT DEFINED COMPILER OR NOT DEFINED INCLUDE_DIR OR NOT DEFINED MAX_KEYS OR NOT DEFINED EXPECT OR NOT DEFINED SOURCE)
    message(FATAL_ERROR "compile-fail test requires COMPILER, INCLUDE_DIR, MAX_KEYS, EXPECT and SOURCE")
endif()

execute_process(
    COMMAND "${COMPILER}" -std=c++20 -fno-exceptions -fno-rtti
            "-DYAUTILS_STATIC_HASH_MAX_KEYS=${MAX_KEYS}"
            "-I${INCLUDE_DIR}"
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
