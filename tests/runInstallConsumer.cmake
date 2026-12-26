if(NOT DEFINED BUILD_DIR OR NOT DEFINED SOURCE_DIR OR NOT DEFINED CTEST_COMMAND
   OR NOT DEFINED CONFIG OR NOT DEFINED GENERATOR OR NOT DEFINED COMPILER)
    message(FATAL_ERROR "install consumer test requires BUILD_DIR, SOURCE_DIR, CTEST_COMMAND, CONFIG, GENERATOR and COMPILER")
endif()

if(NOT DEFINED CXX_FLAGS)
    set(CXX_FLAGS "")
endif()
if(NOT DEFINED EXE_LINKER_FLAGS)
    set(EXE_LINKER_FLAGS "")
endif()

set(prefix "${BUILD_DIR}/installConsumer-prefix")
set(consumerBuild "${prefix}/build")
file(REMOVE_RECURSE "${prefix}")

execute_process(
    COMMAND "${CMAKE_COMMAND}" --install "${BUILD_DIR}" --prefix "${prefix}"
    RESULT_VARIABLE installResult
    OUTPUT_VARIABLE installOutput
    ERROR_VARIABLE installError
)
if(NOT installResult EQUAL 0)
    message(FATAL_ERROR "cpp_utils install failed:\n${installOutput}${installError}")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${SOURCE_DIR}" -B "${consumerBuild}" -G "${GENERATOR}"
            "-DCMAKE_BUILD_TYPE=${CONFIG}"
            "-DCMAKE_PREFIX_PATH=${prefix}"
            "-DCMAKE_CXX_COMPILER=${COMPILER}"
            "-DCMAKE_CXX_FLAGS=${CXX_FLAGS}"
            "-DCMAKE_EXE_LINKER_FLAGS=${EXE_LINKER_FLAGS}"
    RESULT_VARIABLE configureResult
    OUTPUT_VARIABLE configureOutput
    ERROR_VARIABLE configureError
)
if(NOT configureResult EQUAL 0)
    message(FATAL_ERROR "consumer configure failed:\n${configureOutput}${configureError}")
endif()

execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${consumerBuild}"
    RESULT_VARIABLE buildResult
    OUTPUT_VARIABLE buildOutput
    ERROR_VARIABLE buildError
)
if(NOT buildResult EQUAL 0)
    message(FATAL_ERROR "consumer build failed:\n${buildOutput}${buildError}")
endif()

execute_process(
    COMMAND "${CTEST_COMMAND}" --test-dir "${consumerBuild}" --output-on-failure
    RESULT_VARIABLE testResult
    OUTPUT_VARIABLE testOutput
    ERROR_VARIABLE testError
)
if(NOT testResult EQUAL 0)
    message(FATAL_ERROR "consumer run failed:\n${testOutput}${testError}")
endif()
