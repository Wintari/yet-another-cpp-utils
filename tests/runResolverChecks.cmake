if(NOT DEFINED SOURCE_DIR OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "resolver checks require SOURCE_DIR and WORK_DIR")
endif()

file(TO_CMAKE_PATH "${SOURCE_DIR}/cmake/cppUtils.cmake" resolver_include)
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

# Dependency auto-enable and topological order.
set(enable_source "${WORK_DIR}/enable-source")
set(enable_build "${WORK_DIR}/enable-build")
set(enable_libs "${enable_source}/libs")
file(MAKE_DIRECTORY "${enable_libs}/leaf" "${enable_libs}/dependent")
file(WRITE "${enable_libs}/leaf/CMakeLists.txt" "# leaf fixture\n")
file(WRITE "${enable_libs}/dependent/CMakeLists.txt" "# dependent fixture\n")
set(enable_project [=[
cmake_minimum_required(VERSION 3.26)
project(cpp_utils_resolver_enable LANGUAGES NONE)
include("@RESOLVER_CMAKE@")
set(CPP_UTILS_LIBS_ROOT "@FIXTURE_LIBS@")
cpp_utils_declare_library(leaf)
cpp_utils_declare_library(dependent REQUIRES leaf)
cpp_utils_resolve()
get_property(enabled GLOBAL PROPERTY _CPP_UTILS_ENABLED)
message(STATUS "RESOLVER_FIXTURE_ENABLED=${enabled}")
]=])
string(REPLACE "@RESOLVER_CMAKE@" "${resolver_include}" enable_project "${enable_project}")
string(REPLACE "@FIXTURE_LIBS@" "${enable_libs}" enable_project "${enable_project}")
file(WRITE "${enable_source}/CMakeLists.txt" "${enable_project}")
set(resolver_configure_args -S "${enable_source}" -B "${enable_build}")
if(DEFINED GENERATOR)
    list(APPEND resolver_configure_args -G "${GENERATOR}")
endif()
if(DEFINED MAKE_PROGRAM)
    list(APPEND resolver_configure_args "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}")
endif()
execute_process(
    COMMAND "${CMAKE_COMMAND}" ${resolver_configure_args}
            -DCPP_UTILS_WITH_LEAF=OFF -DCPP_UTILS_WITH_DEPENDENT=ON
    RESULT_VARIABLE enable_result
    OUTPUT_VARIABLE enable_output
    ERROR_VARIABLE enable_error
)
if(NOT enable_result EQUAL 0)
    message(FATAL_ERROR "resolver auto-enable fixture failed: ${enable_output}${enable_error}")
endif()
if(NOT enable_output MATCHES "RESOLVER_FIXTURE_ENABLED=leaf;dependent")
    message(FATAL_ERROR "resolver auto-enable fixture produced unexpected order: ${enable_output}${enable_error}")
endif()

# Unknown dependency must be rejected.
set(unknown_source "${WORK_DIR}/unknown-source")
set(unknown_build "${WORK_DIR}/unknown-build")
file(MAKE_DIRECTORY "${unknown_source}")
set(unknown_project [=[
cmake_minimum_required(VERSION 3.26)
project(cpp_utils_resolver_unknown LANGUAGES NONE)
include("@RESOLVER_CMAKE@")
cpp_utils_declare_library(alpha REQUIRES missing)
cpp_utils_resolve()
]=])
string(REPLACE "@RESOLVER_CMAKE@" "${resolver_include}" unknown_project "${unknown_project}")
file(WRITE "${unknown_source}/CMakeLists.txt" "${unknown_project}")
set(resolver_configure_args -S "${unknown_source}" -B "${unknown_build}")
if(DEFINED GENERATOR)
    list(APPEND resolver_configure_args -G "${GENERATOR}")
endif()
if(DEFINED MAKE_PROGRAM)
    list(APPEND resolver_configure_args "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}")
endif()
execute_process(
    COMMAND "${CMAKE_COMMAND}" ${resolver_configure_args}
    RESULT_VARIABLE unknown_result
    OUTPUT_VARIABLE unknown_output
    ERROR_VARIABLE unknown_error
)
if(unknown_result EQUAL 0 OR NOT "${unknown_output}${unknown_error}" MATCHES "requires unknown library missing")
    message(FATAL_ERROR "resolver unknown-dependency check failed: ${unknown_output}${unknown_error}")
endif()

# A dependency cycle must be rejected.
set(cycle_source "${WORK_DIR}/cycle-source")
set(cycle_build "${WORK_DIR}/cycle-build")
file(MAKE_DIRECTORY "${cycle_source}")
set(cycle_project [=[
cmake_minimum_required(VERSION 3.26)
project(cpp_utils_resolver_cycle LANGUAGES NONE)
include("@RESOLVER_CMAKE@")
cpp_utils_declare_library(alpha REQUIRES beta)
cpp_utils_declare_library(beta REQUIRES alpha)
cpp_utils_resolve()
]=])
string(REPLACE "@RESOLVER_CMAKE@" "${resolver_include}" cycle_project "${cycle_project}")
file(WRITE "${cycle_source}/CMakeLists.txt" "${cycle_project}")
set(resolver_configure_args -S "${cycle_source}" -B "${cycle_build}")
if(DEFINED GENERATOR)
    list(APPEND resolver_configure_args -G "${GENERATOR}")
endif()
if(DEFINED MAKE_PROGRAM)
    list(APPEND resolver_configure_args "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}")
endif()
execute_process(
    COMMAND "${CMAKE_COMMAND}" ${resolver_configure_args}
    RESULT_VARIABLE cycle_result
    OUTPUT_VARIABLE cycle_output
    ERROR_VARIABLE cycle_error
)
if(cycle_result EQUAL 0 OR NOT "${cycle_output}${cycle_error}" MATCHES "dependency cycle among")
    message(FATAL_ERROR "resolver cycle check failed: ${cycle_output}${cycle_error}")
endif()
