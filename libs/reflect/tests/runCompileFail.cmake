if(NOT DEFINED COMPILER OR NOT DEFINED INCLUDE_DIR OR NOT DEFINED GENERATED_INCLUDE_DIR OR NOT DEFINED MAX_FIELDS OR NOT DEFINED SOURCE)
    message(FATAL_ERROR "compile-fail test requires COMPILER, INCLUDE_DIR, GENERATED_INCLUDE_DIR, MAX_FIELDS and SOURCE")
endif()

execute_process(
    COMMAND "${COMPILER}" -std=c++20 -fno-exceptions -fno-rtti
            "-DYAUTILS_REFLECT_MAX_FIELDS=${MAX_FIELDS}"
            "-I${INCLUDE_DIR}" "-I${GENERATED_INCLUDE_DIR}"
            -fsyntax-only "${SOURCE}"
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
