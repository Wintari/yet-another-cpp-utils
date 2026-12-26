# Generates the over-limit reflect compile-fail probes for the configured MAX_FIELDS.
if(NOT DEFINED OUTPUT_DIR OR NOT DEFINED MAX_FIELDS)
    message(FATAL_ERROR "generateLimitTests.cmake requires OUTPUT_DIR and MAX_FIELDS")
endif()
if(NOT MAX_FIELDS MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "reflect MAX_FIELDS must be a positive integer, got '${MAX_FIELDS}'")
endif()

file(MAKE_DIRECTORY "${OUTPUT_DIR}")

function(writeSource outputPath content)
    if(EXISTS "${outputPath}")
        file(READ "${outputPath}" previousContent)
        if(previousContent STREQUAL content)
            return()
        endif()
    endif()
    file(WRITE "${outputPath}" "${content}")
endfunction()

math(EXPR fieldCount "${MAX_FIELDS} + 1")
math(EXPR lastFieldIndex "${fieldCount} - 1")

set(fieldDeclarations "")
foreach(index RANGE ${lastFieldIndex})
    string(APPEND fieldDeclarations "    int field${index};\n")
endforeach()

set(tooManyFieldsContent "#include <yautils/reflect.hpp>\n\nstruct TooMany\n{\n${fieldDeclarations}};\n\nstatic_assert(yautils::fieldsCount<TooMany>() == ${fieldCount});\n")
writeSource("${OUTPUT_DIR}/tooManyFields.cpp" "${tooManyFieldsContent}")

math(EXPR requiredFieldCount "${fieldCount} - 1")
math(EXPR lastRequiredFieldIndex "${requiredFieldCount} - 1")

set(requiredFieldDeclarations "")
if(requiredFieldCount GREATER 0)
    foreach(index RANGE ${lastRequiredFieldIndex})
        string(APPEND requiredFieldDeclarations "    int field${index};\n")
    endforeach()
endif()

set(tooManyRequiredFieldsContent "#include <yautils/reflect.hpp>\n\nstruct Required\n{\n    explicit Required(int) noexcept {}\n};\n\nstruct TooMany\n{\n${requiredFieldDeclarations}    Required tail;\n};\n\nstatic_assert(yautils::fieldsCount<TooMany>() == ${fieldCount});\n")
writeSource("${OUTPUT_DIR}/tooManyRequiredFields.cpp" "${tooManyRequiredFieldsContent}")
