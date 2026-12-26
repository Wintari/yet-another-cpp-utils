include_guard(GLOBAL)

include(GNUInstallDirs)

set(CPP_UTILS_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(CPP_UTILS_LIBS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../libs")
get_filename_component(CPP_UTILS_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

# Phase 1: declaration only. Options and metadata are registered here;
# nothing is added to the build until cpp_utils_resolve().
function(cpp_utils_declare_library name)
  cmake_parse_arguments(ARG "" "" "REQUIRES" ${ARGN})
  if(ARG_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "cpp_utils_declare_library(${name}): unexpected arguments: ${ARG_UNPARSED_ARGUMENTS}")
  endif()
  if(NOT name MATCHES "^[a-z][A-Za-z0-9_]*$")
    message(FATAL_ERROR "cpp_utils_declare_library: invalid library name: ${name}")
  endif()
  get_property(_libs GLOBAL PROPERTY _CPP_UTILS_LIBS)
  if(name IN_LIST _libs)
    message(FATAL_ERROR "cpp_utils_declare_library: ${name} is already declared")
  endif()
  string(TOUPPER "${name}" name_upper)
  option(CPP_UTILS_WITH_${name_upper} "Build yautils::${name}" ON)
  set_property(GLOBAL APPEND PROPERTY _CPP_UTILS_LIBS "${name}")
  set_property(GLOBAL PROPERTY _CPP_UTILS_REQUIRES_${name} "${ARG_REQUIRES}")
  set_property(GLOBAL PROPERTY _CPP_UTILS_DIR_${name} "${CPP_UTILS_LIBS_ROOT}/${name}")
endfunction()

# Phase 2: resolve the option/dependency closure, then add enabled subdirs
# in dependency order. Called once after all declarations.
function(cpp_utils_resolve)
  get_property(_resolved GLOBAL PROPERTY _CPP_UTILS_RESOLVED)
  if(_resolved)
    message(FATAL_ERROR "cpp_utils_resolve: already called")
  endif()
  set_property(GLOBAL PROPERTY _CPP_UTILS_RESOLVED TRUE)

  get_property(all GLOBAL PROPERTY _CPP_UTILS_LIBS)
  if(NOT all)
    message(STATUS "cpp_utils: no libraries declared")
    return()
  endif()

  set(enabled "")
  foreach(name IN LISTS all)
    string(TOUPPER "${name}" up)
    if(CPP_UTILS_WITH_${up})
      list(APPEND enabled "${name}")
    endif()
  endforeach()

  set(queue ${enabled})
  while(queue)
    list(POP_FRONT queue name)
    get_property(reqs GLOBAL PROPERTY _CPP_UTILS_REQUIRES_${name})
    foreach(dep IN LISTS reqs)
      if(NOT dep IN_LIST all)
        message(FATAL_ERROR "cpp_utils: ${name} requires unknown library ${dep}")
      endif()
      if(NOT dep IN_LIST enabled)
        list(APPEND enabled "${dep}")
        list(APPEND queue "${dep}")
        string(TOUPPER "${dep}" dep_up)
        if(NOT CPP_UTILS_WITH_${dep_up})
          message(STATUS "cpp_utils: enabling ${dep} (required by ${name})")
          set(CPP_UTILS_WITH_${dep_up} ON CACHE BOOL "Build yautils::${dep}" FORCE)
        endif()
      endif()
    endforeach()
  endwhile()

  set(ordered "")
  set(remaining ${enabled})
  while(remaining)
    set(progress FALSE)
    set(next_remaining ${remaining})
    foreach(name IN LISTS remaining)
      get_property(reqs GLOBAL PROPERTY _CPP_UTILS_REQUIRES_${name})
      set(ready TRUE)
      foreach(dep IN LISTS reqs)
        if(dep IN_LIST enabled AND NOT dep IN_LIST ordered)
          set(ready FALSE)
        endif()
      endforeach()
      if(ready)
        list(APPEND ordered "${name}")
        list(REMOVE_ITEM next_remaining "${name}")
        set(progress TRUE)
      endif()
    endforeach()
    if(NOT progress)
      message(FATAL_ERROR "cpp_utils: dependency cycle among: ${remaining}")
    endif()
    set(remaining ${next_remaining})
  endwhile()

  set_property(GLOBAL PROPERTY _CPP_UTILS_ENABLED "${ordered}")
  if(ordered)
    set_property(GLOBAL PROPERTY _CPP_UTILS_HAS_TARGETS TRUE)
  endif()
  foreach(name IN LISTS ordered)
    get_property(dir GLOBAL PROPERTY _CPP_UTILS_DIR_${name})
    if(NOT EXISTS "${dir}/CMakeLists.txt")
      message(FATAL_ERROR "cpp_utils: missing ${dir}/CMakeLists.txt")
    endif()
    add_subdirectory("${dir}" "${CMAKE_CURRENT_BINARY_DIR}/libs/${name}")
  endforeach()
endfunction()

# Called from libs/<name>/CMakeLists.txt after the resolver enabled the lib.
function(cpp_utils_library name)
  cmake_parse_arguments(ARG "" "TYPE" "SOURCES" ${ARGN})
  if(ARG_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "cpp_utils_library(${name}): unexpected arguments: ${ARG_UNPARSED_ARGUMENTS}")
  endif()
  if(NOT ARG_TYPE)
    set(ARG_TYPE INTERFACE)
  endif()
  if(NOT ARG_TYPE STREQUAL "INTERFACE" AND NOT ARG_TYPE STREQUAL "STATIC" AND NOT ARG_TYPE STREQUAL "SHARED")
    message(FATAL_ERROR "cpp_utils_library(${name}): TYPE must be INTERFACE, STATIC or SHARED")
  endif()
  if(ARG_TYPE STREQUAL "INTERFACE")
    if(ARG_SOURCES)
      message(FATAL_ERROR "cpp_utils_library(${name}): INTERFACE libraries cannot have SOURCES")
    endif()
    add_library(cpp_utils_${name} INTERFACE)
  else()
    if(NOT ARG_SOURCES)
      message(FATAL_ERROR "cpp_utils_library(${name}): TYPE ${ARG_TYPE} requires SOURCES")
    endif()
    add_library(cpp_utils_${name} ${ARG_TYPE} ${ARG_SOURCES})
  endif()
  add_library(yautils::${name} ALIAS cpp_utils_${name})
  set_target_properties(cpp_utils_${name} PROPERTIES EXPORT_NAME ${name})

  set(_scope INTERFACE)
  if(NOT ARG_TYPE STREQUAL "INTERFACE")
    set(_scope PUBLIC)
  endif()
  target_compile_features(cpp_utils_${name} ${_scope} cxx_std_20)
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(cpp_utils_${name} ${_scope} -fno-exceptions -fno-rtti)
  endif()
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_include_directories(cpp_utils_${name} ${_scope}
      $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
      $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
  endif()

  get_property(reqs GLOBAL PROPERTY _CPP_UTILS_REQUIRES_${name})
  foreach(dep IN LISTS reqs)
    target_link_libraries(cpp_utils_${name} ${_scope} yautils::${dep})
  endforeach()
endfunction()

# Called from a lib subdir for its tests (only when BUILD_TESTING is on).
function(cpp_utils_add_test name)
  if(NOT BUILD_TESTING)
    return()
  endif()
  if(NOT ARGN)
    message(FATAL_ERROR "cpp_utils_add_test(${name}) requires at least one source file")
  endif()
  add_executable(cpp_utils_${name}_tests ${ARGN})
  target_link_libraries(cpp_utils_${name}_tests PRIVATE yautils::${name})
  target_include_directories(cpp_utils_${name}_tests PRIVATE "${CPP_UTILS_SOURCE_ROOT}/tests")
  add_test(NAME cpp_utils_${name}_tests COMMAND cpp_utils_${name}_tests)
endfunction()

# Called from a lib subdir after cpp_utils_add_test: register every probe in tests/compileFail.
# EXPECTED is an optional flat list of probe-name / diagnostic-substring pairs. EXTRA_SOURCES adds generated probes.
function(cpp_utils_add_compile_fail_tests name)
  cmake_parse_arguments(ARG "" "" "EXPECTED;EXTRA_SOURCES" ${ARGN})
  if(ARG_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "cpp_utils_add_compile_fail_tests(${name}): unexpected arguments: ${ARG_UNPARSED_ARGUMENTS}")
  endif()
  if(ARG_EXPECTED)
    list(LENGTH ARG_EXPECTED expected_length)
    math(EXPR expected_remainder "${expected_length} % 2")
    if(NOT expected_remainder EQUAL 0)
      message(FATAL_ERROR "cpp_utils_add_compile_fail_tests(${name}): EXPECTED must contain name/diagnostic pairs")
    endif()
  endif()

  file(GLOB compile_fail_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/compileFail/*.cpp")
  list(APPEND compile_fail_sources ${ARG_EXTRA_SOURCES})
  foreach(source IN LISTS compile_fail_sources)
    get_filename_component(case_name "${source}" NAME_WE)
    set(expected "")
    if(ARG_EXPECTED)
      list(FIND ARG_EXPECTED "${case_name}" expected_index)
      if(expected_index EQUAL -1)
        message(FATAL_ERROR "cpp_utils: no expected diagnostic for ${name} compile-fail source ${source}")
      endif()
      math(EXPR expected_value_index "${expected_index} + 1")
      list(GET ARG_EXPECTED ${expected_value_index} expected)
    endif()
    set(probe_target "cpp_utils_${name}_compileFail_${case_name}")
    add_library(${probe_target} OBJECT EXCLUDE_FROM_ALL "${source}")
    target_link_libraries(${probe_target} PRIVATE yautils::${name})
    add_test(
      NAME "cpp_utils_${name}_compileFail_${case_name}"
      COMMAND "${CMAKE_COMMAND}"
              "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
              "-DTARGET=${probe_target}"
              "-DCONFIG=$<CONFIG>"
              "-DEXPECT=${expected}"
              -P "${CPP_UTILS_SOURCE_ROOT}/tests/runCompileFail.cmake"
    )
    set_tests_properties("cpp_utils_${name}_compileFail_${case_name}" PROPERTIES RESOURCE_LOCK cpp_utils_compile_fail)
  endforeach()
endfunction()

# Called from a lib subdir: install target/headers into the shared export set.
function(cpp_utils_install name)
  if(NOT TARGET cpp_utils_${name})
    message(FATAL_ERROR "cpp_utils_install(${name}): target cpp_utils_${name} does not exist")
  endif()
  install(TARGETS cpp_utils_${name} EXPORT cpp_utilsTargets)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/include")
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
  endif()
endfunction()

# Called once at the top level after cpp_utils_resolve().
function(cpp_utils_install_package)
  get_property(_has_targets GLOBAL PROPERTY _CPP_UTILS_HAS_TARGETS)
  if(NOT _has_targets)
    message(STATUS "cpp_utils: no enabled libraries; skipping package export")
    return()
  endif()
  include(CMakePackageConfigHelpers)
  set(_cmake_dir "${CMAKE_INSTALL_LIBDIR}/cmake/cpp_utils")
  install(EXPORT cpp_utilsTargets NAMESPACE yautils:: FILE cpp_utils-targets.cmake DESTINATION "${_cmake_dir}")
  configure_package_config_file(
    "${CPP_UTILS_CMAKE_DIR}/cppUtilsConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/cpp_utils-config.cmake"
    INSTALL_DESTINATION "${_cmake_dir}"
  )
  write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/cpp_utils-config-version.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
  )
  install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/cpp_utils-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/cpp_utils-config-version.cmake"
    DESTINATION "${_cmake_dir}"
  )
endfunction()
