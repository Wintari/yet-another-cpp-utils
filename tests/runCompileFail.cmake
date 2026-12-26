if(NOT DEFINED BUILD_DIR OR NOT DEFINED TARGET)
    message(FATAL_ERROR "compile-fail test requires BUILD_DIR and TARGET")
endif()

set(build_arguments --build "${BUILD_DIR}" --target "${TARGET}")
if(DEFINED CONFIG AND NOT CONFIG STREQUAL "")
    list(APPEND build_arguments --config "${CONFIG}")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" ${build_arguments}
    RESULT_VARIABLE build_result
    OUTPUT_VARIABLE build_output
    ERROR_VARIABLE build_error
)

if(build_result EQUAL 0)
    message(FATAL_ERROR "expected compilation failure: ${TARGET}")
endif()

set(diagnostics "${build_output}${build_error}")
if(NOT diagnostics MATCHES "error:")
    message(FATAL_ERROR "compile failed without a compiler diagnostic: ${TARGET}\n${diagnostics}")
endif()
if(NOT "${EXPECT}" STREQUAL "")
    string(FIND "${diagnostics}" "${EXPECT}" expected_position)
    if(expected_position EQUAL -1)
        message(FATAL_ERROR "compile failed without the expected diagnostic \"${EXPECT}\": ${TARGET}\n${diagnostics}")
    endif()
endif()
