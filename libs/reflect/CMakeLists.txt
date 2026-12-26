set(CPP_UTILS_REFLECT_MAX_FIELDS 64 CACHE STRING "Maximum number of fields supported by reflect")
if(NOT CPP_UTILS_REFLECT_MAX_FIELDS MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "cpp_utils: CPP_UTILS_REFLECT_MAX_FIELDS must be a positive integer")
endif()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/generateFields.cmake")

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

cpp_utils_library(reflect)

target_include_directories(cpp_utils_reflect INTERFACE
    $<BUILD_INTERFACE:${reflectGeneratedIncludeDir}>)
target_compile_definitions(cpp_utils_reflect INTERFACE
    "YAUTILS_REFLECT_MAX_FIELDS=${CPP_UTILS_REFLECT_MAX_FIELDS}")

if(BUILD_TESTING)
    cpp_utils_add_test(reflect tests/reflectTests.cpp)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        target_compile_options(cpp_utils_reflect_tests PRIVATE -Werror=undefined-inline)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        cpp_utils_add_compile_fail_tests(reflect
            INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include;${reflectGeneratedIncludeDir}"
            COMPILE_DEFINITIONS "YAUTILS_REFLECT_MAX_FIELDS=${CPP_UTILS_REFLECT_MAX_FIELDS}"
            EXPECTED
                arrayField "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields"
                arrayFieldMatchingCount "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields"
                baseClass "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields"
                bitField "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields"
                emptyBaseClass "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields"
                fieldsArrayField "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields"
                fieldsTupleArrayField "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields"
                getFieldArrayField "fieldsCount requires a supported simple aggregate without base classes, arrays, references or bit-fields"
                invalidFieldType "getField index is out of range"
                invalidGetFieldIndex "getField index is out of range"
                nonAggregate "fieldsCount requires a non-union class aggregate type"
                privateMember "fieldsCount requires a non-union class aggregate type"
                referenceField "could not determine the field count: the aggregate may have more than maxFields fields or a field that cannot be probed"
                tooManyFields "fieldsCount supports at most maxFields fields"
                tooManyRequiredFields "maxFields"
                topLevelArray "fieldsCount requires a non-union class aggregate type"
                unionType "fieldsCount requires a non-union class aggregate type"
                unprobeableNonempty "fieldsCount found zero fields for a non-empty aggregate"
        )
    endif()
endif()

cpp_utils_install(reflect)
install(FILES "${reflectGeneratedFields}"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/yautils/details")
