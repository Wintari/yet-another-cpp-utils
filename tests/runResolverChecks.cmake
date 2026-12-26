if(NOT DEFINED SOURCE_DIR OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "resolver checks require SOURCE_DIR and WORK_DIR")
endif()

file(TO_CMAKE_PATH "${SOURCE_DIR}/cmake/cppUtils.cmake" resolver_include)
file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}")

function(runResolverFixture fixtureName projectText)
    set(fixtureSource "${WORK_DIR}/${fixtureName}-source")
    set(fixtureBuild "${WORK_DIR}/${fixtureName}-build")
    file(MAKE_DIRECTORY "${fixtureSource}")
    string(REPLACE "@RESOLVER_CMAKE@" "${resolver_include}" projectText "${projectText}")
    file(WRITE "${fixtureSource}/CMakeLists.txt" "${projectText}")
    set(configureArguments -S "${fixtureSource}" -B "${fixtureBuild}")
    if(DEFINED GENERATOR)
        list(APPEND configureArguments -G "${GENERATOR}")
    endif()
    if(DEFINED MAKE_PROGRAM)
        list(APPEND configureArguments "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}")
    endif()
    execute_process(
        COMMAND "${CMAKE_COMMAND}" ${configureArguments} ${ARGN}
        RESULT_VARIABLE fixtureResult
        OUTPUT_VARIABLE fixtureOutput
        ERROR_VARIABLE fixtureError
    )
    set(resolverResult "${fixtureResult}" PARENT_SCOPE)
    set(resolverOutput "${fixtureOutput}${fixtureError}" PARENT_SCOPE)
endfunction()

# Dependency auto-enable and topological order.
set(enable_libs "${WORK_DIR}/enable-source/libs")
file(MAKE_DIRECTORY "${enable_libs}/leaf" "${enable_libs}/dependent")
file(WRITE "${enable_libs}/leaf/CMakeLists.txt" "# leaf fixture\n")
file(WRITE "${enable_libs}/dependent/CMakeLists.txt" "# dependent fixture\n")
set(enableProject [=[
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
string(REPLACE "@FIXTURE_LIBS@" "${enable_libs}" enableProject "${enableProject}")
runResolverFixture(enable "${enableProject}" -DCPP_UTILS_WITH_LEAF=OFF -DCPP_UTILS_WITH_DEPENDENT=ON)
if(NOT resolverResult EQUAL 0)
    message(FATAL_ERROR "resolver auto-enable fixture failed: ${resolverOutput}")
endif()
if(NOT resolverOutput MATCHES "RESOLVER_FIXTURE_ENABLED=leaf;dependent")
    message(FATAL_ERROR "resolver auto-enable fixture produced unexpected order: ${resolverOutput}")
endif()

# Unknown dependency must be rejected.
set(unknownProject [=[
cmake_minimum_required(VERSION 3.26)
project(cpp_utils_resolver_unknown LANGUAGES NONE)
include("@RESOLVER_CMAKE@")
cpp_utils_declare_library(alpha REQUIRES missing)
cpp_utils_resolve()
]=])
runResolverFixture(unknown "${unknownProject}")
if(resolverResult EQUAL 0 OR NOT resolverOutput MATCHES "requires unknown library missing")
    message(FATAL_ERROR "resolver unknown-dependency check failed: ${resolverOutput}")
endif()

# A dependency cycle must be rejected.
set(cycleProject [=[
cmake_minimum_required(VERSION 3.26)
project(cpp_utils_resolver_cycle LANGUAGES NONE)
include("@RESOLVER_CMAKE@")
cpp_utils_declare_library(alpha REQUIRES beta)
cpp_utils_declare_library(beta REQUIRES alpha)
cpp_utils_resolve()
]=])
runResolverFixture(cycle "${cycleProject}")
if(resolverResult EQUAL 0 OR NOT resolverOutput MATCHES "dependency cycle among")
    message(FATAL_ERROR "resolver cycle check failed: ${resolverOutput}")
endif()
