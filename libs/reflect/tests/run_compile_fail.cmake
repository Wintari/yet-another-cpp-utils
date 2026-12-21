if(NOT DEFINED COMPILER OR NOT DEFINED INCLUDE_DIR OR NOT DEFINED SOURCE)
    message(FATAL_ERROR "compile-fail test requires COMPILER, INCLUDE_DIR and SOURCE")
endif()

execute_process(
    COMMAND "${COMPILER}" -std=c++20 -fno-exceptions -fno-rtti -fsyntax-only
            "-I${INCLUDE_DIR}" "${SOURCE}"
    RESULT_VARIABLE compile_result
    OUTPUT_VARIABLE compile_output
    ERROR_VARIABLE compile_error
)

if(compile_result EQUAL 0)
    message(FATAL_ERROR "expected compilation failure: ${SOURCE}")
endif()

if(NOT "${compile_output}${compile_error}" MATCHES "static assertion failed")
    message(FATAL_ERROR "compile failed without expected static assertion diagnostic: ${SOURCE}\n${compile_output}${compile_error}")
endif()
