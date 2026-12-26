set(CPP_UTILS_REFLECT_MAX_FIELDS 64 CACHE STRING "Maximum number of fields supported by reflect")
if(NOT CPP_UTILS_REFLECT_MAX_FIELDS MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "cpp_utils: CPP_UTILS_REFLECT_MAX_FIELDS must be a positive integer")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generateFields.cmake"
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generateLimitTests.cmake")

set(reflectGeneratedIncludeDir "${CMAKE_CURRENT_BINARY_DIR}/generated/include")
set(reflectGeneratedFields "${reflectGeneratedIncludeDir}/yautils/details/reflectFields.hpp")
file(MAKE_DIRECTORY "${reflectGeneratedIncludeDir}/yautils/details")
execute_process(
    COMMAND "${CMAKE_COMMAND}"
            "-DOUTPUT=${reflectGeneratedFields}"
            "-DMAX_FIELDS=${CPP_UTILS_REFLECT_MAX_FIELDS}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generateFields.cmake"
    RESULT_VARIABLE reflectGenerateResult
)
if(NOT reflectGenerateResult EQUAL 0)
    message(FATAL_ERROR "cpp_utils: failed to generate reflectFields.hpp")
endif()

set(reflectGeneratedTestsDir "${CMAKE_CURRENT_BINARY_DIR}/generated/compileFail")
execute_process(
    COMMAND "${CMAKE_COMMAND}"
            "-DOUTPUT_DIR=${reflectGeneratedTestsDir}"
            "-DMAX_FIELDS=${CPP_UTILS_REFLECT_MAX_FIELDS}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generateLimitTests.cmake"
    RESULT_VARIABLE reflectGenerateLimitTestsResult
)
if(NOT reflectGenerateLimitTestsResult EQUAL 0)
    message(FATAL_ERROR "cpp_utils: failed to generate reflect compile-fail tests")
endif()

cpp_utils_library(reflect)

target_include_directories(cpp_utils_reflect INTERFACE
    $<BUILD_INTERFACE:${reflectGeneratedIncludeDir}>)
target_compile_definitions(cpp_utils_reflect INTERFACE
    "YAUTILS_REFLECT_MAX_FIELDS=${CPP_UTILS_REFLECT_MAX_FIELDS}")

if(BUILD_TESTING)
    cpp_utils_add_test(reflect tests/reflectTests.cpp)
    target_compile_definitions(cpp_utils_reflect_tests PRIVATE
        "YAUTILS_REFLECT_TEST_LIMIT=${CPP_UTILS_REFLECT_MAX_FIELDS}")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(cpp_utils_reflect_tests PRIVATE -Werror=undefined-inline)
    endif()

    set(reflectUnsupportedShapeDiagnostic
        "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields")

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        cpp_utils_add_compile_fail_tests(reflect
            EXTRA_SOURCES
                "${reflectGeneratedTestsDir}/tooManyFields.cpp"
                "${reflectGeneratedTestsDir}/tooManyRequiredFields.cpp"
            EXPECTED
                arrayField "${reflectUnsupportedShapeDiagnostic}"
                arrayFieldMatchingCount "${reflectUnsupportedShapeDiagnostic}"
                baseClass "${reflectUnsupportedShapeDiagnostic}"
                bitField "${reflectUnsupportedShapeDiagnostic}"
                emptyBaseClass "${reflectUnsupportedShapeDiagnostic}"
                fieldsArrayField "${reflectUnsupportedShapeDiagnostic}"
                fieldsTupleArrayField "${reflectUnsupportedShapeDiagnostic}"
                getFieldArrayField "${reflectUnsupportedShapeDiagnostic}"
                invalidFieldType "fieldsCount"
                invalidGetFieldIndex "fieldsCount"
                nonAggregate "fieldsCount"
                privateMember "fieldsCount"
                referenceField "could not determine the field count: the aggregate may have more than maxFields fields or a field that cannot be probed"
                tooManyFields "fieldsCount supports at most maxFields fields"
                tooManyRequiredFields "maxFields"
                topLevelArray "fieldsCount"
                unionType "fieldsCount"
                unprobeableNonempty "fieldsCount found zero fields for a non-empty aggregate"
        )
    endif()
endif()

cpp_utils_install(reflect)
install(FILES "${reflectGeneratedFields}"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/yautils/details")
