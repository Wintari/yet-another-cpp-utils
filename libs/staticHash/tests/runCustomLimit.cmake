if(NOT DEFINED COMPILER OR NOT DEFINED INCLUDE_DIR OR NOT DEFINED VALID_SOURCE OR NOT DEFINED OVERFLOW_SOURCE)
    message(FATAL_ERROR "customLimit test requires COMPILER, INCLUDE_DIR, VALID_SOURCE and OVERFLOW_SOURCE")
endif()

execute_process(
    COMMAND "${COMPILER}" -std=c++20 -fno-exceptions -fno-rtti
            "-DYAUTILS_STATIC_HASH_MAX_KEYS=64"
            "-I${INCLUDE_DIR}"
            -fsyntax-only "${VALID_SOURCE}"
    RESULT_VARIABLE valid_result
    OUTPUT_VARIABLE valid_output
    ERROR_VARIABLE valid_error
)
if(NOT valid_result EQUAL 0)
    message(FATAL_ERROR "expected compilation success at maxKeys=64: ${VALID_SOURCE}\n${valid_output}${valid_error}")
endif()

execute_process(
    COMMAND "${COMPILER}" -std=c++20 -fno-exceptions -fno-rtti
            "-DYAUTILS_STATIC_HASH_MAX_KEYS=64"
            "-I${INCLUDE_DIR}"
            -fsyntax-only "${OVERFLOW_SOURCE}"
    RESULT_VARIABLE overflow_result
    OUTPUT_VARIABLE overflow_output
    ERROR_VARIABLE overflow_error
)
if(overflow_result EQUAL 0)
    message(FATAL_ERROR "expected compilation failure at maxKeys=64 for 65 entries: ${OVERFLOW_SOURCE}")
endif()
if(NOT "${overflow_output}${overflow_error}" MATCHES "static assertion failed")
    message(FATAL_ERROR "custom-limit overflow compiled without a static_assert diagnostic: ${OVERFLOW_SOURCE}\n${overflow_output}${overflow_error}")
endif()
if(NOT "${overflow_output}${overflow_error}" MATCHES "supports at most maxKeys entries")
    message(FATAL_ERROR "custom-limit overflow failed without the expected diagnostic: ${OVERFLOW_SOURCE}\n${overflow_output}${overflow_error}")
endif()
