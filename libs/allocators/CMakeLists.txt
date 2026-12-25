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
        cpp_utils_add_compile_fail_tests(allocators
            INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include;${CMAKE_CURRENT_SOURCE_DIR}/../intrusiveContainers/include;${CMAKE_CURRENT_SOURCE_DIR}/../intrusivePtr/include"
            EXPECTED
                blockBytesTooSmall "BlockAllocator blockBytes is too small"
                alignmentNotPowerOfTwo "BlockAllocator alignment must be a power of two"
                alignmentTooSmall "BlockAllocator alignment is too small"
                zeroAlignment "BlockAllocator alignment must be a power of two"
                zeroBlocksPerChunk "BlockAllocator blocksPerChunk must be positive"
                geometryOverflow "BlockAllocator geometry overflows std::size_t"
                alignmentRoundingOverflow "BlockAllocator geometry overflows std::size_t"
        )
    endif()
endif()

cpp_utils_install(allocators)
