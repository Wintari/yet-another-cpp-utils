#include <yautils/allocators/blockAllocator.hpp>

#include "allocationProbe.hpp"
#include <testSupport.hpp>

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

using testSupport::arrayAt;
using testSupport::check;
using testSupport::isAligned;
using yautils::allocators::BlockAllocator;

namespace
{
void* allocateOrdinaryStorage(std::size_t size) noexcept
{
    auto& state   = allocationProbe::state();
    void* pointer = std::malloc(size == 0 ? 1 : size);
    if (pointer != nullptr)
    {
        ++state.allocationCount;
    }
    return pointer;
}

void releaseOrdinaryStorage(void* pointer) noexcept
{
    auto& state = allocationProbe::state();
    if (pointer != nullptr)
    {
        ++state.deallocationCount;
        std::free(pointer);
    }
}

void* allocateAlignedStorage(std::size_t size, std::size_t alignment) noexcept
{
    auto& state = allocationProbe::state();
    ++state.alignedAllocationAttempts;
    if (state.failNextAlignedAllocation)
    {
        state.failNextAlignedAllocation = false;
        return nullptr;
    }
    if (state.alignedAllocationFailuresRemaining != 0)
    {
        --state.alignedAllocationFailuresRemaining;
        return nullptr;
    }
    if (alignment == 0 or not std::has_single_bit(alignment) or
        alignment > std::numeric_limits<std::size_t>::max() - sizeof(void*))
    {
        return nullptr;
    }

    const std::size_t requestedBytes = size == 0 ? 1 : size;
    const std::size_t overhead       = alignment - 1 + sizeof(void*);
    if (requestedBytes > std::numeric_limits<std::size_t>::max() - overhead)
    {
        return nullptr;
    }

    auto* raw = static_cast<std::byte*>(std::malloc(requestedBytes + overhead));
    if (raw == nullptr)
    {
        return nullptr;
    }

    void*       aligned = raw + sizeof(void*);
    std::size_t space   = requestedBytes + alignment - 1;
    void*       pointer = std::align(alignment, requestedBytes, aligned, space);
    if (pointer == nullptr)
    {
        std::free(raw);
        return nullptr;
    }
    auto* slot = static_cast<void**>(pointer);
    slot[-1]   = raw;

    ++state.alignedAllocationCount;
    if (state.alignedHistoryCount < allocationProbe::maxRecordedAlignedAllocations)
    {
        auto& record     = arrayAt(state.alignedHistory, state.alignedHistoryCount);
        record.pointer   = pointer;
        record.size      = size;
        record.alignment = alignment;
        ++state.alignedHistoryCount;
    }
    return pointer;
}

void releaseAlignedStorage(void* pointer) noexcept
{
    auto& state = allocationProbe::state();
    if (pointer != nullptr)
    {
        ++state.alignedDeallocationCount;
        auto* slot = static_cast<void**>(pointer);
        std::free(slot[-1]);
    }
}

template <std::size_t blockBytes, std::size_t alignment, std::size_t blocksPerChunk>
void verifyChunkGeometry()
{
    constexpr std::size_t expectedStride = ((blockBytes + alignment - 1) / alignment) * alignment;
    allocationProbe::reset();
    {
        BlockAllocator<blockBytes, alignment, blocksPerChunk> allocator;
        std::array<void*, blocksPerChunk>                     blocks {};

        check(allocator.blockSize() == blockBytes, "blockSize() returns blockBytes");
        check(allocator.blockAlignment() == alignment, "blockAlignment() returns alignment");

        for (std::size_t blockIndex = 0; blockIndex < blocksPerChunk; ++blockIndex)
        {
            arrayAt(blocks, blockIndex) = allocator.allocateBlock();
            check(arrayAt(blocks, blockIndex) != nullptr, "chunk supplies every requested block");
            check(isAligned(arrayAt(blocks, blockIndex), alignment), "block address respects alignment");
        }

        check(allocationProbe::state().alignedAllocationCount == 1, "one chunk supplies all slots");
        check(allocationProbe::state().allocationCount == 0, "chunk allocation uses aligned new only");

        for (std::size_t blockIndex = 0; blockIndex < blocksPerChunk; ++blockIndex)
        {
            auto* bytes = static_cast<std::byte*>(arrayAt(blocks, blockIndex));
            for (std::size_t byteIndex = 0; byteIndex < blockBytes; ++byteIndex)
            {
                bytes[byteIndex] = static_cast<std::byte>((blockIndex + byteIndex) & 0xFFU);
            }
        }

        for (std::size_t blockIndex = 0; blockIndex < blocksPerChunk; ++blockIndex)
        {
            const auto* bytes  = static_cast<const std::byte*>(arrayAt(blocks, blockIndex));
            bool        intact = true;
            for (std::size_t byteIndex = 0; byteIndex < blockBytes; ++byteIndex)
            {
                intact = intact and bytes[byteIndex] == static_cast<std::byte>((blockIndex + byteIndex) & 0xFFU);
            }
            check(intact, "exactly blockBytes writable bytes are isolated per slot");
        }

        std::array<std::uintptr_t, blocksPerChunk> addresses {};
        for (std::size_t blockIndex = 0; blockIndex < blocksPerChunk; ++blockIndex)
        {
            arrayAt(addresses, blockIndex) = reinterpret_cast<std::uintptr_t>(arrayAt(blocks, blockIndex));
        }
        std::sort(addresses.begin(), addresses.end());
        auto previous = addresses.begin();
        auto current  = previous;
        for (++current; current != addresses.end(); ++current, ++previous)
        {
            check(*current - *previous == expectedStride, "slot stride is alignUp(blockBytes, alignment)");
        }
    }
    check(allocationProbe::state().alignedDeallocationCount == 1, "destructor frees the chunk once");
}

void testGeometry()
{
    verifyChunkGeometry<17, 32, 8>();
    verifyChunkGeometry<24, 8, 4>();
    verifyChunkGeometry<17, 8, 3>();
    verifyChunkGeometry<sizeof(yautils::allocators::details::FreeBlock),
                        alignof(yautils::allocators::details::FreeBlock),
                        1>();
    verifyChunkGeometry<4096, 4096, 8>();
}

void testChunkGranularityAndGrowth()
{
    allocationProbe::reset();
    {
        BlockAllocator<32, 16, 3> allocator;
        std::array<void*, 4>      blocks {};
        for (std::size_t blockIndex = 0; blockIndex < 3; ++blockIndex)
        {
            arrayAt(blocks, blockIndex) = allocator.allocateBlock();
        }
        check(allocationProbe::state().alignedAllocationCount == 1, "three blocks come from one chunk");

        arrayAt(blocks, 3) = allocator.allocateBlock();
        check(arrayAt(blocks, 3) != nullptr, "fourth block is allocated");
        check(allocationProbe::state().alignedAllocationCount == 2, "growth happens only after the chunk is exhausted");
        for (std::size_t blockIndex = 0; blockIndex < 3; ++blockIndex)
        {
            check(arrayAt(blocks, 3) != arrayAt(blocks, blockIndex), "the new chunk is distinct");
        }
    }
    check(allocationProbe::state().alignedDeallocationCount == 2, "both chunks are freed by the destructor");
}

void testLifoReuseAndNullRelease()
{
    allocationProbe::reset();
    {
        BlockAllocator<16, 8, 3> allocator;
        allocator.releaseBlock(nullptr);
        check(allocationProbe::state().alignedAllocationCount == 0, "null release does not grow");

        auto* first = allocator.allocateBlock();
        allocator.releaseBlock(nullptr);
        auto*       second = allocator.allocateBlock();
        const auto* third  = allocator.allocateBlock();
        check(allocationProbe::state().alignedAllocationCount == 1, "null release leaves the free stack unchanged");
        check(first != nullptr and second != nullptr and third != nullptr, "chunk blocks are available");
        check(first != second and second != third and first != third, "checked-out blocks are distinct");

        allocator.releaseBlock(first);
        allocator.releaseBlock(second);
        check(allocator.allocateBlock() == second, "the most recently released block is reused first");
        check(allocator.allocateBlock() == first, "the older released block is reused second");
        check(allocationProbe::state().alignedAllocationCount == 1, "LIFO reuse does not acquire a chunk");

        const auto* fourth = allocator.allocateBlock();
        check(fourth != nullptr, "an exhausted free stack grows again");
        check(allocationProbe::state().alignedAllocationCount == 2, "growth occurs only when the free stack is empty");
    }
    check(allocationProbe::state().alignedDeallocationCount == 2, "both chunks are released on destruction");
}

void testFailedChunkAllocationAndRetry()
{
    allocationProbe::reset();
    {
        BlockAllocator<16, 8, 2> allocator;
        allocationProbe::state().failNextAlignedAllocation = true;
        check(allocator.allocateBlock() == nullptr, "failed chunk allocation reports nullptr");
        check(allocationProbe::state().alignedAllocationAttempts == 1, "one allocation is attempted");
        check(allocationProbe::state().alignedAllocationCount == 0, "the failed allocation is not recorded as a block");

        auto* first = allocator.allocateBlock();
        check(first != nullptr, "allocation can retry after a failed chunk");
        check(allocationProbe::state().alignedAllocationCount == 1, "the retry acquires one chunk");
        auto* second = allocator.allocateBlock();
        check(second != nullptr, "the rest of the chunk remains available");

        std::memset(first, 0x5A, 16);
        std::memset(second, 0xA5, 16);
        allocationProbe::state().failNextAlignedAllocation = true;
        check(allocator.allocateBlock() == nullptr, "failed growth reports nullptr");
        check(allocationProbe::state().alignedAllocationCount == 1, "failed growth does not create a chunk");
        check(static_cast<std::byte*>(first)[0] == std::byte {0x5A}, "checked-out block stays intact");
        check(static_cast<std::byte*>(second)[0] == std::byte {0xA5}, "second block stays intact");

        const auto* retried = allocator.allocateBlock();
        check(retried != nullptr, "growth succeeds on a later retry");
        check(allocationProbe::state().alignedAllocationCount == 2, "the retry allocates a new chunk");
    }
    check(allocationProbe::state().alignedDeallocationCount == 2, "all acquired chunks are still freed");
}

void testDestructorReleasesSeveralChunks()
{
    allocationProbe::reset();
    {
        BlockAllocator<24, 8, 2> allocator;
        std::array<void*, 5>     blocks {};
        for (auto& block : blocks)
        {
            block = allocator.allocateBlock();
            check(block != nullptr, "allocator provides a block without prior releases");
        }
        check(allocationProbe::state().alignedAllocationCount == 3, "five blocks require three chunks");
        check(allocationProbe::state().allocationCount == 0, "no auxiliary normal allocations occur");
    }
    check(allocationProbe::state().alignedDeallocationCount == 3, "destructor frees all three chunks once");
}

}  // namespace

// libc++ declares these functions with implementation-reserved parameter names,
// so matching them would violate the project identifier rules.
// NOLINTBEGIN(readability-inconsistent-declaration-parameter-name)
void* operator new(std::size_t size)
{
    void* pointer = allocateOrdinaryStorage(size);
    if (pointer == nullptr)
    {
        std::terminate();
    }
    return pointer;
}

void* operator new(std::size_t size, const std::nothrow_t&) noexcept
{
    return allocateOrdinaryStorage(size);
}

void* operator new[](std::size_t size)
{
    return ::operator new(size);
}

void* operator new[](std::size_t size, const std::nothrow_t& nothrow) noexcept
{
    return ::operator new(size, nothrow);
}

void* operator new(std::size_t size, std::align_val_t alignment)
{
    void* pointer = allocateAlignedStorage(size, static_cast<std::size_t>(alignment));
    if (pointer == nullptr)
    {
        std::terminate();
    }
    return pointer;
}

void* operator new(std::size_t size, std::align_val_t alignment, const std::nothrow_t&) noexcept
{
    return allocateAlignedStorage(size, static_cast<std::size_t>(alignment));
}

void* operator new[](std::size_t size, std::align_val_t alignment)
{
    return ::operator new(size, alignment);
}

void* operator new[](std::size_t size, std::align_val_t alignment, const std::nothrow_t& nothrow) noexcept
{
    return ::operator new(size, alignment, nothrow);
}

void operator delete(void* pointer) noexcept
{
    releaseOrdinaryStorage(pointer);
}

void operator delete(void* pointer, std::size_t) noexcept
{
    releaseOrdinaryStorage(pointer);
}

void operator delete[](void* pointer) noexcept
{
    releaseOrdinaryStorage(pointer);
}

void operator delete[](void* pointer, std::size_t) noexcept
{
    releaseOrdinaryStorage(pointer);
}

void operator delete(void* pointer, std::align_val_t) noexcept
{
    releaseAlignedStorage(pointer);
}

void operator delete(void* pointer, std::size_t, std::align_val_t) noexcept
{
    releaseAlignedStorage(pointer);
}

void operator delete[](void* pointer, std::align_val_t) noexcept
{
    releaseAlignedStorage(pointer);
}

void operator delete[](void* pointer, std::size_t, std::align_val_t) noexcept
{
    releaseAlignedStorage(pointer);
}

// NOLINTEND(readability-inconsistent-declaration-parameter-name)

using CheckedAllocator = BlockAllocator<17, 32, 8>;

static_assert(CheckedAllocator::blockSize() == 17);
static_assert(CheckedAllocator::blockAlignment() == 32);
static_assert(noexcept(std::declval<CheckedAllocator&>().allocateBlock()));
static_assert(noexcept(std::declval<CheckedAllocator&>().releaseBlock(nullptr)));
static_assert(std::is_nothrow_default_constructible_v<CheckedAllocator>);
static_assert(std::is_nothrow_destructible_v<CheckedAllocator>);
static_assert(not std::is_copy_constructible_v<CheckedAllocator>);
static_assert(not std::is_move_constructible_v<CheckedAllocator>);
static_assert(not std::is_copy_assignable_v<CheckedAllocator>);
static_assert(not std::is_move_assignable_v<CheckedAllocator>);

void runArenaTests();
bool allocateArenaFromSecondTranslationUnit() noexcept;
int  runArenaTerminationProbe(const char* mode);

int main(int argc, char** argv)
{
    if (argc == 2)
    {
        const int terminationResult = runArenaTerminationProbe(argv[1]);
        if (terminationResult >= 0)
        {
            return terminationResult;
        }
    }

    testGeometry();
    testChunkGranularityAndGrowth();
    testLifoReuseAndNullRelease();
    testFailedChunkAllocationAndRetry();
    testDestructorReleasesSeveralChunks();
    runArenaTests();
    check(allocateArenaFromSecondTranslationUnit(), "arena header links from two translation units");

    if (testSupport::failureCount() != 0)
    {
        std::cerr << testSupport::failureCount() << " failure(s)\n";
        return 1;
    }
    return 0;
}
