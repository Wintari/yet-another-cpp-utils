cpp_utils_library(allocators)

if(BUILD_TESTING)
    cpp_utils_add_test(allocators tests/blockAllocatorTests.cpp tests/arenaTests.cpp tests/arenaSecondTranslationUnit.cpp)

    add_test(NAME cpp_utils_allocators_terminateZeroAlignment
             COMMAND cpp_utils_allocators_tests --expect-terminate-zero-alignment)
    add_test(NAME cpp_utils_allocators_terminateNonPowerOfTwoAlignment
             COMMAND cpp_utils_allocators_tests --expect-terminate-non-power-of-two-alignment)
    add_test(NAME cpp_utils_allocators_terminateInvalidAlignmentBeforeZeroSize
             COMMAND cpp_utils_allocators_tests --expect-terminate-invalid-alignment-before-zero-size)

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        file(GLOB allocatorsCompileFailSources CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/compileFail/*.cpp")
        foreach(allocatorsCompileFailSource IN LISTS allocatorsCompileFailSources)
            get_filename_component(allocatorsCompileFailName "${allocatorsCompileFailSource}" NAME_WE)
            if(allocatorsCompileFailName STREQUAL "blockBytesTooSmall")
                set(allocatorsCompileFailExpected "BlockAllocator blockBytes is too small")
            elseif(allocatorsCompileFailName STREQUAL "alignmentNotPowerOfTwo")
                set(allocatorsCompileFailExpected "BlockAllocator alignment must be a power of two")
            elseif(allocatorsCompileFailName STREQUAL "alignmentTooSmall")
                set(allocatorsCompileFailExpected "BlockAllocator alignment is too small")
            elseif(allocatorsCompileFailName STREQUAL "zeroAlignment")
                set(allocatorsCompileFailExpected "BlockAllocator alignment must be a power of two")
            elseif(allocatorsCompileFailName STREQUAL "zeroBlocksPerChunk")
                set(allocatorsCompileFailExpected "BlockAllocator blocksPerChunk must be positive")
            elseif(allocatorsCompileFailName STREQUAL "geometryOverflow"
                   OR allocatorsCompileFailName STREQUAL "alignmentRoundingOverflow")
                set(allocatorsCompileFailExpected "BlockAllocator geometry overflows std::size_t")
            else()
                message(FATAL_ERROR "cpp_utils: no expected diagnostic for allocators compile-fail source ${allocatorsCompileFailSource}")
            endif()
            add_test(
                NAME "cpp_utils_allocators_compileFail_${allocatorsCompileFailName}"
                COMMAND "${CMAKE_COMMAND}"
                        "-DCOMPILER=${CMAKE_CXX_COMPILER}"
                        "-DALLOCATORS_INCLUDE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/include"
                        "-DINTRUSIVE_CONTAINERS_INCLUDE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/../intrusiveContainers/include"
                        "-DINTRUSIVE_PTR_INCLUDE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/../intrusivePtr/include"
                        "-DEXPECT=${allocatorsCompileFailExpected}"
                        "-DSOURCE=${allocatorsCompileFailSource}"
                        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runCompileFail.cmake"
            )
        endforeach()
    endif()
endif()

cpp_utils_install(allocators)