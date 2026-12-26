cmake_minimum_required(VERSION 3.26)
project(cpp_utils VERSION 0.1.0 LANGUAGES CXX)

include(CTest)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/cppUtils.cmake")

cpp_utils_declare_library(expected)
cpp_utils_declare_library(reflect)
cpp_utils_declare_library(staticHash)
cpp_utils_declare_library(intrusiveContainers)
cpp_utils_declare_library(intrusivePtr)
cpp_utils_declare_library(allocators REQUIRES intrusiveContainers intrusivePtr)

cpp_utils_resolve()
cpp_utils_install_package()

if(BUILD_TESTING)
  add_test(
    NAME cpp_utils_resolver_checks
    COMMAND "${CMAKE_COMMAND}"
            "-DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
            "-DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/resolverChecks"
            "-DGENERATOR=${CMAKE_GENERATOR}"
            "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runResolverChecks.cmake"
  )
endif()

if(BUILD_TESTING
   AND TARGET cpp_utils_expected
   AND TARGET cpp_utils_reflect
   AND TARGET cpp_utils_staticHash
   AND TARGET cpp_utils_intrusiveContainers
   AND TARGET cpp_utils_intrusivePtr
   AND TARGET cpp_utils_allocators)
  add_test(
    NAME cpp_utils_install_consumer
    COMMAND "${CMAKE_COMMAND}"
            "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
            "-DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/installConsumer"
            "-DCTEST_COMMAND=${CMAKE_CTEST_COMMAND}"
            "-DCONFIG=${CMAKE_BUILD_TYPE}"
            "-DGENERATOR=${CMAKE_GENERATOR}"
            "-DCOMPILER=${CMAKE_CXX_COMPILER}"
            "-DCXX_FLAGS=${CMAKE_CXX_FLAGS}"
            "-DEXE_LINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runInstallConsumer.cmake"
  )
endif()
