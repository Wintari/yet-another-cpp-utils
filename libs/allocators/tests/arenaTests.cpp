#include "yautils/allocators/arena.hpp"
#include "yautils/allocators/blockAllocator.hpp"

#include "allocationProbe.hpp"
#include "testSupport.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <new>
#include <string_view>
#include <type_traits>
#include <utility>

using allocatorTestSupport::arrayAt;
using allocatorTestSupport::check;
using yautils::allocators::Arena;
using yautils::allocators::BlockAllocator;
using yautils::allocators::BlockSource;
using yautils::allocators::defaultArenaBlockSize;
using yautils::allocators::makeArena;
using yautils::intrusive::Ptr;

namespace
{
inline constexpr std::size_t sourceStorageBytes = 4096;
inline constexpr std::size_t sourceMaxBlocks    = 8;

class RecordingSource
{
public:
    RecordingSource(std::size_t initialBlockSize, std::size_t initialBlockAlignment) noexcept
        : blockSizeValue(initialBlockSize)
        , blockAlignmentValue(initialBlockAlignment)
    {
    }

    [[nodiscard]] std::size_t blockSize() noexcept
    {
        ++blockSizeCalls;
        return blockSizeValue;
    }

    [[nodiscard]] std::size_t blockAlignment() noexcept
    {
        ++blockAlignmentCalls;
        return blockAlignmentValue;
    }

    [[nodiscard]] void* allocateBlock() noexcept
    {
        ++allocateCalls;
        if (failNextAllocation)
        {
            failNextAllocation = false;
            return nullptr;
        }
        if (acquiredCount >= sourceMaxBlocks)
        {
            return nullptr;
        }

        void* block                      = arrayAt(storage, acquiredCount).data();
        arrayAt(acquired, acquiredCount) = block;
        ++acquiredCount;
        return block;
    }

    void releaseBlock(void* block) noexcept
    {
        ++releaseCalls;
        if (releasedCount < sourceMaxBlocks)
        {
            arrayAt(released, releasedCount) = block;
            ++releasedCount;
        }
    }

    alignas(4096) std::array<std::array<std::byte, sourceStorageBytes>, sourceMaxBlocks> storage {};
    std::array<void*, sourceMaxBlocks> acquired {};
    std::array<void*, sourceMaxBlocks> released {};
    std::size_t                        blockSizeValue      = 0;
    std::size_t                        blockAlignmentValue = 0;
    std::size_t                        blockSizeCalls      = 0;
    std::size_t                        blockAlignmentCalls = 0;
    std::size_t                        allocateCalls       = 0;
    std::size_t                        releaseCalls        = 0;
    std::size_t                        acquiredCount       = 0;
    std::size_t                        releasedCount       = 0;
    bool                               failNextAllocation  = false;
};

bool isAligned(const void* pointer, std::size_t alignment) noexcept
{
    return (reinterpret_cast<std::uintptr_t>(pointer) & (alignment - 1)) == 0;
}

bool pointerInBlock(const void* pointer, const void* block, std::size_t blockBytes) noexcept
{
    if (pointer == nullptr or block == nullptr)
    {
        return false;
    }
    const auto address = reinterpret_cast<std::uintptr_t>(pointer);
    const auto start   = reinterpret_cast<std::uintptr_t>(block);
    return address >= start and address - start < blockBytes;
}

std::size_t offsetInBlock(const void* block, const void* pointer) noexcept
{
    return static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(pointer) -
                                    reinterpret_cast<std::uintptr_t>(block));
}

bool returnsEveryNonHomeBlockOnce(const RecordingSource& source) noexcept
{
    if (source.acquiredCount == 0)
    {
        return source.releaseCalls == 0 and source.releasedCount == 0;
    }
    const std::size_t expectedReleases = source.acquiredCount - 1;
    if (source.releaseCalls != expectedReleases or source.releasedCount != expectedReleases)
    {
        return false;
    }
    for (std::size_t index = 1; index < source.acquiredCount; ++index)
    {
        std::size_t matches = 0;
        for (std::size_t releasedIndex = 0; releasedIndex < source.releasedCount; ++releasedIndex)
        {
            matches += arrayAt(source.released, releasedIndex) == arrayAt(source.acquired, index) ? 1U : 0U;
        }
        if (matches != 1)
        {
            return false;
        }
    }
    for (std::size_t releasedIndex = 0; releasedIndex < source.releasedCount; ++releasedIndex)
    {
        if (arrayAt(source.released, releasedIndex) == arrayAt(source.acquired, 0))
        {
            return false;
        }
    }
    return true;
}

struct NonTrivialObject
{
    static inline int destroyed = 0;
    int               value     = 17;

    NonTrivialObject() noexcept                          = default;
    NonTrivialObject(const NonTrivialObject&)            = delete;
    NonTrivialObject& operator=(const NonTrivialObject&) = delete;
    NonTrivialObject(NonTrivialObject&&)                 = delete;
    NonTrivialObject& operator=(NonTrivialObject&&)      = delete;
    ~NonTrivialObject() noexcept { ++destroyed; }
};

void testArenaCreationAndGeometry()
{
    allocationProbe::reset();
    RecordingSource source(512, 64);

    {
        Ptr<Arena> arena = makeArena(source);
        check(static_cast<bool>(arena), "makeArena returns an arena for a usable source");
        if (not arena)
        {
            return;
        }

        check(source.acquiredCount == 1, "creation acquires the first block");
        check(source.blockSizeCalls == 1 and source.blockAlignmentCalls == 1, "creation reads source geometry once");
        const auto* block = arrayAt(source.acquired, 0);
        check(isAligned(block, 64), "source block honours its alignment");
        check(pointerInBlock(arena.get(), block, 512), "Arena object lies inside the first block");
        check(allocationProbe::state().allocationCount == 0 and allocationProbe::state().alignedAllocationCount == 0,
              "custom-source creation makes no global allocation");

        auto* first = arena->allocate(1);
        check(first != nullptr, "first-block storage remains usable");
        if (first != nullptr)
        {
            check(pointerInBlock(first, block, 512), "first allocation comes from the first block");
        }
        check(source.allocateCalls == 1 and source.releaseCalls == 0, "hot allocation does not touch the source");
        check(source.blockSizeCalls == 1 and source.blockAlignmentCalls == 1,
              "geometry methods are not read during allocation");
    }

    check(returnsEveryNonHomeBlockOnce(source), "the last owner retains the sole home block");
    check(allocationProbe::state().allocationCount == 0 and allocationProbe::state().alignedAllocationCount == 0,
          "the source-backed arena adds no global allocations");
}

void testArenaCreationFailures()
{
    allocationProbe::reset();
    {
        RecordingSource tinySource(1, alignof(void*));
        Ptr<Arena>      tinyArena = makeArena(tinySource);
        check(not tinyArena, "too-small source geometry returns an empty arena");
        check(tinySource.allocateCalls == 0, "too-small geometry is rejected before allocateBlock");
        check(tinySource.allocateCalls == 0 and tinySource.releaseCalls == 0,
              "too-small geometry changes no source block state");
    }

    RecordingSource unavailableSource(512, 64);
    unavailableSource.failNextAllocation = true;
    Ptr<Arena> unavailableArena          = makeArena(unavailableSource);
    check(not unavailableArena, "initial allocateBlock returning nullptr produces an empty pointer");
    check(unavailableSource.allocateCalls == 1, "initial source allocation is attempted once");
    check(unavailableSource.acquiredCount == 0 and unavailableSource.releaseCalls == 0,
          "the failed initial block is not recorded as acquired");
    check(not unavailableSource.failNextAllocation, "the source null result was consumed");
    check(allocationProbe::state().allocationCount == 0 and allocationProbe::state().alignedAllocationCount == 0,
          "arena construction never allocates its own auxiliary state");
}

void testArenaAllocationSemantics()
{
    allocationProbe::reset();
    RecordingSource source(4096, 64);
    for (auto& block : source.storage)
    {
        block.fill(std::byte {0xA5});
    }

    {
        Ptr<Arena> arena = makeArena(source);
        check(static_cast<bool>(arena), "arena for allocation tests is created");
        if (not arena)
        {
            return;
        }
        auto* block = arrayAt(source.acquired, 0);

        check(arena->allocate(0) == nullptr, "allocate(0) returns nullptr");
        check(arena->allocate(0, 16) == nullptr, "zero-size request with valid alignment returns nullptr");
        check(source.allocateCalls == 1 and source.releaseCalls == 0, "zero-size requests do not touch the source");

        auto* first = arena->allocate(16, 16);
        check(first != nullptr, "first aligned allocation succeeds");
        if (first == nullptr)
        {
            return;
        }
        auto* second = arena->allocate(16, 16);
        check(second == first + 16, "consecutive allocations add no per-object header");
        check(isAligned(first, 16) and isAligned(second, 16), "requested alignment is honoured");

        bool untouched = true;
        for (std::size_t index = 0; index < 32; ++index)
        {
            untouched = untouched and first[index] == std::byte {0xA5};
        }
        check(untouched, "successful allocation neither initializes nor writes returned bytes");

        for (std::size_t alignment = 1; alignment <= 64; alignment *= 2)
        {
            auto* value = arena->allocate(1, alignment);
            check(value != nullptr, "all power-of-two alignments up to 64 are accepted");
            if (value != nullptr)
            {
                check(isAligned(value, alignment), "allocated address satisfies its requested alignment");
                check(pointerInBlock(value, block, 4096), "aligned allocation stays inside the current block");
            }
        }

        auto* defaultAligned = arena->allocate(1);
        check(defaultAligned != nullptr, "default-alignment allocation succeeds");
        if (defaultAligned != nullptr)
        {
            check(isAligned(defaultAligned, alignof(std::max_align_t)),
                  "default alignment is alignof(std::max_align_t)");
        }

        check(source.allocateCalls == 1 and source.releaseCalls == 0, "in-capacity requests do not call the source");
        check(source.blockSizeCalls == 1 and source.blockAlignmentCalls == 1,
              "in-capacity requests do not reread geometry");
        check(allocationProbe::state().allocationCount == 0 and allocationProbe::state().alignedAllocationCount == 0,
              "arena hot path makes no global allocation");
    }

    check(returnsEveryNonHomeBlockOnce(source), "arena destruction retains the sole home block");
}

void testArenaGrowthAndAbandonedTail()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = makeArena(source);
        check(static_cast<bool>(arena), "growth test arena is created");
        if (not arena)
        {
            return;
        }

        source.blockSizeValue      = 1;
        source.blockAlignmentValue = 1;
        auto* block0               = arrayAt(source.acquired, 0);
        auto* initial              = arena->allocate(1, 1);
        check(initial != nullptr, "growth test starts with a first-block allocation");
        if (initial == nullptr)
        {
            return;
        }
        check(pointerInBlock(initial, block0, 1024), "initial allocation is in the first block");

        const std::size_t offset0    = offsetInBlock(block0, initial);
        const std::size_t remaining0 = 1024 - offset0 - 1;
        check(remaining0 > 8, "first block has a usable remainder");
        if (remaining0 <= 8)
        {
            return;
        }

        auto* fill = arena->allocate(remaining0 - 8, 1);
        check(fill != nullptr, "request that leaves an eight-byte tail succeeds");
        if (fill == nullptr)
        {
            return;
        }
        check(fill + (remaining0 - 8) == static_cast<std::byte*>(block0) + 1024 - 8,
              "first block is left with the expected tail");
        check(source.allocateCalls == 1, "filling within the first block does not grow");

        auto* grown = arena->allocate(9, 1);
        check(grown != nullptr, "nine bytes trigger growth when eight remain");
        check(source.allocateCalls == 2, "growth requests exactly one block from the same source");
        check(source.acquiredCount == 2 and source.releaseCalls == 0, "one fresh block is linked without release");
        if (grown == nullptr or source.acquiredCount < 2)
        {
            return;
        }
        check(pointerInBlock(grown, arrayAt(source.acquired, 1), 1024), "grown allocation lies in the fresh block");

        auto* fromNewBlock = arena->allocate(1, 1);
        check(fromNewBlock != nullptr, "small allocation after growth succeeds");
        if (fromNewBlock != nullptr)
        {
            check(pointerInBlock(fromNewBlock, arrayAt(source.acquired, 1), 1024),
                  "small allocation uses the current block");
            check(not pointerInBlock(fromNewBlock, block0, 1024), "abandoned tail is never reused");
        }
        check(source.allocateCalls == 2, "using the current block does not grow again");
        check(source.blockSizeCalls == 1 and source.blockAlignmentCalls == 1,
              "growth uses cached geometry after source fields change");

        const std::size_t remaining1 = 1024 - offsetInBlock(arrayAt(source.acquired, 1), fromNewBlock) - 1;
        auto*             grownAgain = arena->allocate(remaining1 + 1, 1);
        check(grownAgain != nullptr, "a second growth request succeeds");
        check(source.allocateCalls == 3 and source.acquiredCount == 3, "repeated growth uses the original source");
        if (grownAgain != nullptr and source.acquiredCount == 3)
        {
            check(pointerInBlock(grownAgain, arrayAt(source.acquired, 2), 1024),
                  "second grown allocation lies in the newest block");
        }
        check(source.blockSizeCalls == 1 and source.blockAlignmentCalls == 1,
              "all growth keeps the cached source geometry");
    }

    check(returnsEveryNonHomeBlockOnce(source), "all non-home grown blocks return to the source exactly once");
}

void testArenaImpossibleRequest()
{
    allocationProbe::reset();
    RecordingSource source(512, 64);
    {
        Ptr<Arena> arena = makeArena(source);
        check(static_cast<bool>(arena), "impossible-request test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "impossible-request setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }
        auto* impossible = arena->allocate(511, 1);
        check(impossible == nullptr, "a request larger than a fresh block is impossible");
        check(source.allocateCalls == 1, "impossible request does not call allocateBlock");
        check(source.releaseCalls == 0, "impossible request does not release a block");

        auto* unchanged = arena->allocate(1, 1);
        check(unchanged == first + 1, "impossible request leaves the bump position unchanged");
    }

    check(returnsEveryNonHomeBlockOnce(source), "impossible-request arena retains its home block");
}

void testArenaRejectsUnusableFreshBlock()
{
    allocationProbe::reset();
    RecordingSource source(1024, 512);
    {
        Ptr<Arena> arena = makeArena(source);
        check(static_cast<bool>(arena), "unusable-candidate test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(8, 1);
        check(first != nullptr, "unusable-candidate setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }

        auto* rejected = arena->allocate(1024 - 32, 512);
        check(rejected == nullptr, "fresh block that cannot hold the aligned request returns nullptr");
        check(source.allocateCalls == 2, "one fresh block is requested for the failed allocation");
        check(source.acquiredCount == 2, "only the initial block was successfully acquired before failure");
        check(source.releaseCalls == 1, "the unusable fresh block is released immediately");
        if (source.releasedCount == 1)
        {
            check(arrayAt(source.released, 0) == arrayAt(source.acquired, 1),
                  "the released candidate is the fresh block");
        }

        auto* after = arena->allocate(8, 1);
        check(after != nullptr, "arena remains usable after rejecting a fresh block");
        if (after != nullptr)
        {
            check(after == first + 8, "rejected candidate leaves the old cursor unchanged");
            check(pointerInBlock(after, arrayAt(source.acquired, 0), 1024),
                  "old block remains current after rejection");
        }
    }

    check(returnsEveryNonHomeBlockOnce(source), "rejected candidate is returned once while the home block is retained");
}

void testArenaFailedGrowthAndRetry()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = makeArena(source);
        check(static_cast<bool>(arena), "failed-growth test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "failed-growth setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }
        *first                        = std::byte {0x5A};
        const std::size_t offset0     = offsetInBlock(arrayAt(source.acquired, 0), first);
        const std::size_t requestSize = 1024 - offset0;
        source.failNextAllocation     = true;

        auto* failed = arena->allocate(requestSize, 1);
        check(failed == nullptr, "failed growth returns nullptr");
        check(source.allocateCalls == 2, "failed growth calls allocateBlock exactly once");
        check(source.acquiredCount == 1 and source.releaseCalls == 0, "no block is added or released by failure");
        check(first[0] == std::byte {0x5A}, "checked-out data stays intact after failed growth");

        auto* small = arena->allocate(1, 1);
        check(small == first + 1, "failed growth leaves the bump position unchanged");
        check(source.allocateCalls == 2, "subsequent fitting allocation does not retry growth");

        auto* recovered = arena->allocate(requestSize, 1);
        check(recovered != nullptr, "allocation succeeds after the source recovers");
        check(source.allocateCalls == 3 and source.acquiredCount == 2,
              "recovery requests one block from the same source");
        if (recovered != nullptr and source.acquiredCount == 2)
        {
            check(pointerInBlock(recovered, arrayAt(source.acquired, 1), 1024),
                  "recovered allocation uses the new block");
        }
    }

    check(returnsEveryNonHomeBlockOnce(source), "failed growth returns every non-home successful block exactly once");
}

void testArenaOwnershipAndExactReturn()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = makeArena(source);
        check(static_cast<bool>(arena), "ownership test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "ownership test initial allocation succeeds");
        if (first == nullptr)
        {
            return;
        }
        const std::size_t request1 = 1024 - offsetInBlock(arrayAt(source.acquired, 0), first);
        auto*             second   = arena->allocate(request1, 1);
        check(second != nullptr and source.acquiredCount == 2, "first growth raises the block count to two");
        if (second == nullptr or source.acquiredCount != 2)
        {
            return;
        }

        const std::size_t remaining1 = 1024 - offsetInBlock(arrayAt(source.acquired, 1), second) - request1;
        auto*             third      = arena->allocate(remaining1 + 1, 1);
        check(third != nullptr and source.acquiredCount == 3, "second growth raises the block count to three");
        if (third == nullptr or source.acquiredCount != 3)
        {
            return;
        }

        Ptr<Arena> copy = arena;
        arena.reset();
        check(not arena and static_cast<bool>(copy), "copy survives reset of the original owner");
        check(source.releaseCalls == 0, "blocks stay alive while a copy owns the arena");
        auto* fromCopy = copy->allocate(1, 1);
        check(fromCopy != nullptr, "surviving copy keeps the arena usable");
        check(source.releaseCalls == 0, "later allocation still keeps copies alive");

        copy.reset();
        check(source.releaseCalls == source.acquiredCount - 1, "last owner returns every non-home block");
    }

    check(returnsEveryNonHomeBlockOnce(source), "every non-home arena block is returned exactly once");
    check(allocationProbe::state().allocationCount == 0 and allocationProbe::state().alignedAllocationCount == 0,
          "custom-source arena ownership makes no auxiliary global allocation");
}

void testArenaDefaultSource()
{
    static_assert(defaultArenaBlockSize == 4096);
    allocationProbe::reset();
    {
        Ptr<Arena> arena = makeArena();
        check(static_cast<bool>(arena), "makeArena() succeeds with the new-backed source");
        if (not arena)
        {
            return;
        }

        check(allocationProbe::state().alignedAllocationCount == 1, "default arena acquires one first block");
        check(allocationProbe::state().allocationCount == 0, "default arena uses aligned new only");
        if (allocationProbe::state().alignedHistoryCount < 1)
        {
            return;
        }
        const auto& firstBlock = arrayAt(allocationProbe::state().alignedHistory, 0);
        check(firstBlock.size == defaultArenaBlockSize, "default block has 4096 bytes");
        check(firstBlock.alignment == defaultArenaBlockSize, "default block requests 4096-byte alignment");
        check(isAligned(firstBlock.pointer, 4096), "default block address is 4096-aligned");
        check(pointerInBlock(arena.get(), firstBlock.pointer, 4096),
              "default Arena lives in the first new-backed block");

        auto* first = arena->allocate(1);
        check(first != nullptr, "default arena serves an allocation from its first block");
        if (first != nullptr)
        {
            check(pointerInBlock(first, firstBlock.pointer, 4096), "default first allocation is in the first block");
        }
        check(allocationProbe::state().alignedAllocationCount == 1, "first-block allocation does not grow");

        auto* grown = arena->allocate(4000);
        check(grown != nullptr, "default arena grows when its first block is exhausted");
        check(allocationProbe::state().alignedAllocationCount == 2, "default growth allocates one new block");
        if (grown != nullptr and allocationProbe::state().alignedHistoryCount >= 2)
        {
            check(pointerInBlock(grown, arrayAt(allocationProbe::state().alignedHistory, 1).pointer, 4096),
                  "default grown allocation lies in the new block");
        }

        auto* small = arena->allocate(1);
        check(small != nullptr, "default arena continues from its current block");
        check(allocationProbe::state().alignedAllocationCount == 2,
              "small allocation after growth does not grow again");

        auto* grownAgain = arena->allocate(4000);
        check(grownAgain != nullptr, "default arena grows repeatedly");
        check(allocationProbe::state().alignedAllocationCount == 3, "each default growth creates one block");
        for (std::size_t index = 0; index < allocationProbe::state().alignedHistoryCount; ++index)
        {
            const auto& record = arrayAt(allocationProbe::state().alignedHistory, index);
            check(record.size == defaultArenaBlockSize and record.alignment == defaultArenaBlockSize,
                  "every default block has 4096-byte size and alignment");
            check(isAligned(record.pointer, 4096), "every default block is 4096-aligned");
        }
        check(allocationProbe::state().allocationCount == 0, "default growth never uses ordinary new");
    }
    check(allocationProbe::state().alignedDeallocationCount == 2, "default arena deletes only its two non-home blocks");
}

void testArenaDefaultSourceFailure()
{
    allocationProbe::reset();
    allocationProbe::state().failNextAlignedAllocation = true;
    {
        Ptr<Arena> arena = makeArena();
        check(not arena, "failed default first-block allocation returns an empty pointer");
        check(allocationProbe::state().alignedAllocationAttempts == 1, "default initialization attempts one block");
        check(allocationProbe::state().alignedAllocationCount == 0, "failed default allocation records no block");
    }
    check(allocationProbe::state().alignedDeallocationCount == 0, "failed default creation deletes nothing");
    check(not allocationProbe::state().failNextAlignedAllocation,
          "the injected default allocation failure is consumed");

    {
        Ptr<Arena> retry = makeArena();
        check(static_cast<bool>(retry), "default arena creation succeeds after the failure");
        check(allocationProbe::state().alignedAllocationCount == 1, "retry acquires its first block");
    }
    check(allocationProbe::state().alignedDeallocationCount == 0, "retried default arena retains its home block");
}

void testArenaDoesNotRunUserDestructors()
{
    allocationProbe::reset();
    NonTrivialObject::destroyed = 0;
    {
        RecordingSource source(512, 64);
        Ptr<Arena>      arena = makeArena(source);
        check(static_cast<bool>(arena), "destructor-test arena is created");
        if (not arena)
        {
            return;
        }

        auto* storage = arena->allocate(sizeof(NonTrivialObject), alignof(NonTrivialObject));
        check(storage != nullptr, "arena returns storage for a non-trivial object");
        if (storage == nullptr)
        {
            return;
        }
        auto* object = ::new(static_cast<void*>(storage)) NonTrivialObject();
        check(object->value == 17 and NonTrivialObject::destroyed == 0,
              "placement construction in arena storage succeeds");
        arena.reset();
        check(NonTrivialObject::destroyed == 0, "arena destruction does not call user object destructors");
        check(source.releaseCalls == 0, "the home block is retained after arena destruction");
    }
}

void testBlockAllocatorAsBlockSource()
{
    static_assert(BlockSource<BlockAllocator<4096, 4096, 16>>);
    static_assert(BlockSource<BlockAllocator<1024, 64, 2>>);

    allocationProbe::reset();
    {
        BlockAllocator<1024, 64, 2> blockSource;
        {
            Ptr<Arena> arena = makeArena(blockSource);
            check(static_cast<bool>(arena), "BlockAllocator satisfies BlockSource at runtime");
            if (arena)
            {
                auto* storage = arena->allocate(8, 8);
                check(storage != nullptr, "arena backed by BlockAllocator serves allocations");
            }
        }
        check(allocationProbe::state().alignedDeallocationCount == 0,
              "arena release keeps its home block in the live BlockAllocator without deleting chunks");
        check(allocationProbe::state().alignedAllocationCount == 1, "BlockAllocator supplied a chunk for the arena");

        check(blockSource.allocateBlock() != nullptr, "the free sibling block is still returned by the allocator");
        check(allocationProbe::state().alignedAllocationCount == 1,
              "the retained home block is not reused by the allocator");
        check(blockSource.allocateBlock() != nullptr, "the exhausted allocator grows again");
        check(allocationProbe::state().alignedAllocationCount == 2,
              "the allocator cannot reuse its home block because Arena retained it");
    }
    check(allocationProbe::state().alignedDeallocationCount == 2, "BlockAllocator destroys both chunks afterwards");
}

}  // namespace

void runArenaTests()
{
    testArenaCreationAndGeometry();
    testArenaCreationFailures();
    testArenaAllocationSemantics();
    testArenaGrowthAndAbandonedTail();
    testArenaImpossibleRequest();
    testArenaRejectsUnusableFreshBlock();
    testArenaFailedGrowthAndRetry();
    testArenaOwnershipAndExactReturn();
    testArenaDefaultSource();
    testArenaDefaultSourceFailure();
    testArenaDoesNotRunUserDestructors();
    testBlockAllocatorAsBlockSource();
}

int runArenaTerminationProbe(const char* mode)
{
    const std::string_view modeView(mode);
    if (modeView != "--expect-terminate-zero-alignment" and
        modeView != "--expect-terminate-non-power-of-two-alignment" and
        modeView != "--expect-terminate-invalid-alignment-before-zero-size")
    {
        return -1;
    }

    RecordingSource source(512, 64);
    Ptr<Arena>      arenaValue = makeArena(source);
    if (not arenaValue)
    {
        return 1;
    }
    std::set_terminate([]() noexcept { std::_Exit(0); });
    if (modeView == "--expect-terminate-zero-alignment")
    {
        static_cast<void>(arenaValue->allocate(1, 0));
    }
    else if (modeView == "--expect-terminate-non-power-of-two-alignment")
    {
        static_cast<void>(arenaValue->allocate(1, 3));
    }
    else
    {
        static_cast<void>(arenaValue->allocate(0, 3));
    }
    return 1;
}

static_assert(std::is_class_v<Arena>);
static_assert(not std::is_copy_constructible_v<Arena>);
static_assert(not std::is_move_constructible_v<Arena>);
static_assert(noexcept(std::declval<Arena&>().allocate(1)));
static_assert(noexcept(std::declval<Arena&>().allocate(1, alignof(std::max_align_t))));
static_assert(noexcept(std::declval<const Arena&>().addRef()));
static_assert(noexcept(std::declval<const Arena&>().release()));
static_assert(noexcept(makeArena(std::declval<RecordingSource&>())));
static_assert(noexcept(makeArena()));
