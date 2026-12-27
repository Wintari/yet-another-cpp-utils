#include <yautils/allocators/arena.hpp>
#include <yautils/allocators/blockAllocator.hpp>

#include "allocationProbe.hpp"
#include <testSupport.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <limits>
#include <new>
#include <string_view>
#include <type_traits>
#include <utility>

using testSupport::arrayAt;
using testSupport::check;
using testSupport::isAligned;
using yautils::allocators::Arena;
using yautils::allocators::BlockAllocator;
using yautils::allocators::BlockSource;
using yautils::allocators::defaultArenaBlockSize;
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

bool returnsEveryBlockOnce(const RecordingSource& source) noexcept
{
    if (source.releaseCalls != source.acquiredCount or source.releasedCount != source.releaseCalls)
    {
        return false;
    }
    for (std::size_t index = 0; index < source.acquiredCount; ++index)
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
    return true;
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

struct alignas(32) CreatedObject
{
    static inline int constructed = 0;
    static inline int destroyed   = 0;

    int firstValue  = 0;
    int secondValue = 0;

    CreatedObject() noexcept { ++constructed; }

    CreatedObject(int first, int second) noexcept : firstValue(first), secondValue(second) { ++constructed; }

    CreatedObject(const CreatedObject&)            = delete;
    CreatedObject& operator=(const CreatedObject&) = delete;
    CreatedObject(CreatedObject&&)                 = delete;
    CreatedObject& operator=(CreatedObject&&)      = delete;

    ~CreatedObject() noexcept { ++destroyed; }
};

struct PlainAggregate
{
    int firstValue;
    int secondValue;
};

struct ThrowingArenaObject
{
    int value;

    ThrowingArenaObject() noexcept(false) : value(0) {}
    explicit ThrowingArenaObject(int initial) noexcept(false) : value(initial) {}
};

template <typename ValueT, typename... ArgumentsT>
concept ArenaCanCreate =
    requires(Arena& arena, ArgumentsT&&... arguments) { arena.create<ValueT>(std::forward<ArgumentsT>(arguments)...); };

template <typename ValueT>
concept ArenaCanCreateArray = requires(Arena& arena, std::size_t count) { arena.createArray<ValueT>(count); };

static_assert(ArenaCanCreate<CreatedObject, int, int>);
static_assert(ArenaCanCreateArray<CreatedObject>);
static_assert(not ArenaCanCreate<ThrowingArenaObject>);
static_assert(not ArenaCanCreate<ThrowingArenaObject, int>);
static_assert(not ArenaCanCreateArray<ThrowingArenaObject>);
static_assert(not ArenaCanCreate<int[3]>);
static_assert(not ArenaCanCreateArray<int[3]>);
static_assert(noexcept(std::declval<Arena&>().reset()));
static_assert(noexcept(std::declval<Arena&>().create<CreatedObject>(1, 2)));
static_assert(noexcept(std::declval<Arena&>().createArray<CreatedObject>(2)));

void testArenaCreationAndGeometry()
{
    allocationProbe::reset();
    RecordingSource source(512, 64);

    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "Arena::create returns an arena for a usable source");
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

    check(returnsEveryBlockOnce(source), "the last owner returns the first block exactly once");
    check(allocationProbe::state().allocationCount == 0 and allocationProbe::state().alignedAllocationCount == 0,
          "the source-backed arena adds no global allocations");
}

void testArenaCreationFailures()
{
    allocationProbe::reset();
    {
        RecordingSource tinySource(1, alignof(void*));
        Ptr<Arena>      tinyArena = Arena::create(tinySource);
        check(not tinyArena, "too-small source geometry returns an empty arena");
        check(tinySource.allocateCalls == 0 and tinySource.releaseCalls == 0,
              "too-small geometry is rejected before allocateBlock and changes no source block state");
    }

    RecordingSource unavailableSource(512, 64);
    unavailableSource.failNextAllocation = true;
    Ptr<Arena> unavailableArena          = Arena::create(unavailableSource);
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
        Ptr<Arena> arena = Arena::create(source);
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

    check(returnsEveryBlockOnce(source), "arena destruction returns the retained block once");
}

void testArenaGrowthAndAbandonedTail()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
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

    check(returnsEveryBlockOnce(source), "all grown blocks return to the source exactly once");
}

void testArenaOversizedRequestUsesDedicatedBlock()
{
    allocationProbe::reset();
    RecordingSource source(512, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "oversized-request test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "oversized-request setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }

        constexpr std::size_t headerBytes   = sizeof(yautils::allocators::details::ArenaBlockHeader);
        const std::size_t     oversizedSize = 512 - headerBytes + 1;
        auto*                 oversized     = arena->allocate(oversizedSize, 16);
        check(oversized != nullptr, "a request larger than a fresh regular block uses a dedicated block");
        if (oversized != nullptr)
        {
            check(isAligned(oversized, 16), "dedicated block storage honours the requested alignment");
            check(not pointerInBlock(oversized, arrayAt(source.acquired, 0), 512),
                  "dedicated block storage is not inside the source block");
            oversized[0]                 = std::byte {0x11};
            oversized[oversizedSize - 1] = std::byte {0x22};
            check(oversized[0] == std::byte {0x11} and oversized[oversizedSize - 1] == std::byte {0x22},
                  "dedicated block covers the requested size");
        }
        check(source.allocateCalls == 1, "oversized request does not call allocateBlock");
        check(source.releaseCalls == 0, "oversized request does not release a source block");
        check(allocationProbe::state().alignedAllocationCount == 1,
              "oversized request allocates one dedicated heap block");
        if (allocationProbe::state().alignedHistoryCount >= 1)
        {
            const auto& record = arrayAt(allocationProbe::state().alignedHistory, 0);
            check(pointerInBlock(oversized, record.pointer, record.size) and record.size >= oversizedSize + headerBytes,
                  "dedicated block allocation has the expected containing block and size");
        }

        auto* unchanged = arena->allocate(1, 1);
        check(unchanged == first + 1, "dedicated block leaves the bump position unchanged");
    }

    check(returnsEveryBlockOnce(source), "oversized-request arena still returns its source block once");
    check(allocationProbe::state().alignedDeallocationCount == 1,
          "oversized-request dedicated block is deallocated once");
}

void testArenaOversizedAlignedRequestUsesDedicatedBlock()
{
    allocationProbe::reset();
    RecordingSource source(1024, 512);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "aligned oversized-request test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(8, 1);
        check(first != nullptr, "aligned oversized-request setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }

        auto* oversized = arena->allocate(1024 - 32, 512);
        check(oversized != nullptr,
              "a request whose alignment exceeds a fresh block's capacity uses a dedicated block");
        if (oversized != nullptr)
        {
            check(isAligned(oversized, 512), "dedicated block storage is aligned to the oversized alignment");
        }
        check(source.allocateCalls == 1, "a request that cannot fit a fresh regular block does not call the source");
        check(source.acquiredCount == 1 and source.releaseCalls == 0,
              "no source block is acquired for the oversized aligned request");
        check(allocationProbe::state().alignedAllocationCount == 1, "one dedicated aligned heap block is allocated");

        auto* after = arena->allocate(8, 1);
        check(after != nullptr, "arena remains usable after a dedicated oversized request");
        if (after != nullptr)
        {
            check(after == first + 8, "dedicated oversized request leaves the old cursor unchanged");
            check(pointerInBlock(after, arrayAt(source.acquired, 0), 1024), "old block remains current");
        }
    }

    check(returnsEveryBlockOnce(source), "oversized aligned request leaves source ownership intact");
    check(allocationProbe::state().alignedDeallocationCount == 1,
          "oversized aligned dedicated block is deallocated once");
}

void testArenaSourceFailureFallsBackToHeapBlock()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "source-exhaustion fallback test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "source-exhaustion setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }
        *first                        = std::byte {0x5A};
        const std::size_t offset0     = offsetInBlock(arrayAt(source.acquired, 0), first);
        const std::size_t requestSize = 1024 - offset0;
        source.failNextAllocation     = true;

        auto* fallback = arena->allocate(requestSize, 1);
        check(fallback != nullptr, "source exhaustion falls back to a heap-backed regular block");
        check(source.allocateCalls == 2, "the exhausted source is asked exactly once");
        check(source.acquiredCount == 1 and source.releaseCalls == 0, "the failed source call adds no block");
        check(allocationProbe::state().alignedAllocationCount == 1,
              "source exhaustion allocates one heap fallback block");
        if (allocationProbe::state().alignedHistoryCount >= 1)
        {
            const auto& record = arrayAt(allocationProbe::state().alignedHistory, 0);
            check(record.size == 1024 and record.alignment == 64,
                  "the fallback block reuses the source block geometry");
            check(pointerInBlock(fallback, record.pointer, 1024),
                  "the fallback allocation lies in the heap fallback block");
        }
        check(first[0] == std::byte {0x5A}, "checked-out data stays intact after source exhaustion");

        auto* small = arena->allocate(1, 1);
        check(small == fallback + requestSize, "subsequent allocation continues in the fallback block");
        check(source.allocateCalls == 2, "subsequent allocation does not retry the exhausted source");

        auto* recovered = arena->allocate(requestSize, 1);
        check(recovered != nullptr, "allocation succeeds after the source recovers");
        check(source.allocateCalls == 3 and source.acquiredCount == 2,
              "recovered growth requests one block from the original source");
        if (recovered != nullptr and source.acquiredCount == 2)
        {
            check(pointerInBlock(recovered, arrayAt(source.acquired, 1), 1024),
                  "recovered allocation uses the new source block");
        }
    }

    check(returnsEveryBlockOnce(source), "source blocks after the heap fallback are returned exactly once");
    check(allocationProbe::state().alignedDeallocationCount == 1, "the heap fallback block is deallocated once");
}

void testArenaOwnershipAndExactReturn()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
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
        check(source.releaseCalls == source.acquiredCount, "last owner returns every retained block");
    }

    check(returnsEveryBlockOnce(source), "every arena block is returned exactly once");
    check(allocationProbe::state().allocationCount == 0 and allocationProbe::state().alignedAllocationCount == 0,
          "custom-source arena ownership makes no auxiliary global allocation");
}

void testArenaDefaultSource()
{
    static_assert(defaultArenaBlockSize == 4096);
    allocationProbe::reset();
    {
        Ptr<Arena> arena = Arena::create();
        check(static_cast<bool>(arena), "Arena::create() succeeds with the new-backed source");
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
    check(allocationProbe::state().alignedDeallocationCount == 3, "default arena deletes all three blocks");
}

void testArenaDefaultSourceFailure()
{
    allocationProbe::reset();
    allocationProbe::state().alignedAllocationFailuresRemaining = 1;
    {
        Ptr<Arena> arena = Arena::create();
        check(not arena, "failed default first-block allocation returns an empty pointer");
        check(allocationProbe::state().alignedAllocationAttempts == 1, "default initialization attempts one block");
        check(allocationProbe::state().alignedAllocationCount == 0, "failed default allocation records no block");
    }
    check(allocationProbe::state().alignedDeallocationCount == 0, "failed default creation deletes nothing");
    check(allocationProbe::state().alignedAllocationFailuresRemaining == 0,
          "the injected default allocation failure is consumed");

    {
        Ptr<Arena> retry = Arena::create();
        check(static_cast<bool>(retry), "default arena creation succeeds after the failure");
        check(allocationProbe::state().alignedAllocationCount == 1, "retry acquires its first block");
    }
    check(allocationProbe::state().alignedDeallocationCount == 1, "retried default arena releases its block");
}

void testArenaDoesNotRunUserDestructors()
{
    allocationProbe::reset();
    NonTrivialObject::destroyed = 0;
    {
        RecordingSource source(512, 64);
        Ptr<Arena>      arena = Arena::create(source);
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
        object->~NonTrivialObject();
        check(NonTrivialObject::destroyed == 1, "caller ends the placed object lifetime explicitly");
        arena->reset();
        check(NonTrivialObject::destroyed == 1, "arena reset does not invoke the destructor again");
        arena.reset();
        check(NonTrivialObject::destroyed == 1, "arena destruction does not invoke the destructor again");
    }
}

void testArenaReset()
{
    allocationProbe::reset();
    {
        RecordingSource source(1024, 64);
        Ptr<Arena>      arena = Arena::create(source);
        check(static_cast<bool>(arena), "reset test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "reset setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }
        const auto* homeBlock = arrayAt(source.acquired, 0);
        check(pointerInBlock(first, homeBlock, 1024), "reset setup starts in the home block");

        arena->reset();
        check(source.releaseCalls == 0, "reset without growth does not call the source");
        check(source.allocateCalls == 1, "reset without growth does not request a block");
        auto* afterSimpleReset = arena->allocate(1, 1);
        check(afterSimpleReset == first, "reset rewinds the bump to the post-Arena position");

        const std::size_t offset0    = offsetInBlock(homeBlock, afterSimpleReset);
        const std::size_t request1   = 1024 - offset0;
        auto*             firstGrown = arena->allocate(request1, 1);
        check(firstGrown != nullptr and source.acquiredCount == 2, "reset setup grows once");
        if (firstGrown == nullptr or source.acquiredCount != 2)
        {
            return;
        }

        const std::size_t remaining1  = 1024 - offsetInBlock(arrayAt(source.acquired, 1), firstGrown) - request1;
        auto*             secondGrown = arena->allocate(remaining1 + 1, 1);
        check(secondGrown != nullptr and source.acquiredCount == 3, "reset setup grows twice");
        if (secondGrown == nullptr or source.acquiredCount != 3)
        {
            return;
        }

        const std::size_t allocateCallsBeforeReset = source.allocateCalls;
        arena->reset();
        check(source.releaseCalls == source.acquiredCount - 1, "reset returns every non-home block");
        check(returnsEveryNonHomeBlockOnce(source), "reset returns exactly the non-home blocks once");
        check(source.allocateCalls == allocateCallsBeforeReset, "reset does not request a block");
        check(source.blockSizeCalls == 1 and source.blockAlignmentCalls == 1, "reset rereads no geometry");

        auto* afterReset = arena->allocate(1, 1);
        check(afterReset == first, "reset restores the home bump position");
        check(source.acquiredCount == 3, "reset keeps only the existing home block");

        Ptr<Arena> copy = arena;
        arena.reset();
        check(static_cast<bool>(copy), "reset does not change the arena reference count");
        check(source.releaseCalls == source.acquiredCount - 1,
              "dropping one owner after reset does not release the home block");
        auto* afterCopy = copy->allocate(1, 1);
        check(afterCopy == first + 1, "a remaining owner observes the same bump position");

        copy->reset();
        check(source.releaseCalls == source.acquiredCount - 1, "repeated reset releases no block twice");
        check(source.allocateCalls == allocateCallsBeforeReset, "repeated reset does not allocate");
        auto* afterSecondReset = copy->allocate(1, 1);
        check(afterSecondReset == first, "second reset restores the bump position again");

        copy.reset();
        check(returnsEveryBlockOnce(source), "final release after reset returns all blocks exactly once");
    }
}

void testArenaResetThenGrowAgain()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "reset-regrow arena is created");
        if (not arena)
        {
            return;
        }

        auto* initial = arena->allocate(1, 1);
        check(initial != nullptr, "reset-regrow setup allocation succeeds");
        if (initial == nullptr)
        {
            return;
        }
        const std::size_t offset0    = offsetInBlock(arrayAt(source.acquired, 0), initial);
        const std::size_t request1   = 1024 - offset0;
        auto*             firstGrown = arena->allocate(request1, 1);
        check(firstGrown != nullptr and source.acquiredCount == 2, "reset-regrow setup grows once");
        if (firstGrown == nullptr or source.acquiredCount != 2)
        {
            return;
        }

        arena->reset();
        check(source.releaseCalls == 1, "first reset releases the only non-home block");
        auto* afterReset = arena->allocate(1, 1);
        check(afterReset == initial, "reset-regrow allocation restarts from the home position");
        auto* grownAgain = arena->allocate(request1, 1);
        check(grownAgain != nullptr, "allocation grows again after reset");
        if (grownAgain == nullptr)
        {
            return;
        }

        arena->reset();
        check(source.releaseCalls == 2, "second reset releases the reacquired non-home block");
    }

    check(returnsEveryBlockOnce(source), "final release after regrowth returns all blocks exactly once");
}

void testArenaCreateObject()
{
    allocationProbe::reset();
    CreatedObject::constructed = 0;
    CreatedObject::destroyed   = 0;
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "create test arena is created");
        if (not arena)
        {
            return;
        }

        auto* object = arena->create<CreatedObject>(7, 9);
        check(object != nullptr, "create constructs an object");
        if (object == nullptr)
        {
            return;
        }
        check(object->firstValue == 7 and object->secondValue == 9, "create forwards constructor arguments");
        check(CreatedObject::constructed == 1 and CreatedObject::destroyed == 0, "create constructs exactly once");
        check(isAligned(object, alignof(CreatedObject)), "create returns properly aligned storage");
        check(pointerInBlock(object, arrayAt(source.acquired, 0), 1024), "created object lies in arena storage");
        check(source.allocateCalls == 1, "create stays on the hot path when storage is available");

        const std::size_t used      = offsetInBlock(arrayAt(source.acquired, 0), object) + sizeof(CreatedObject);
        const std::size_t remaining = 1024 - used;
        if (remaining > 0)
        {
            check(arena->allocate(remaining, 1) != nullptr, "create failure setup can exhaust the home block");
        }

        source.failNextAllocation = true;
        auto* fallback            = arena->create<CreatedObject>(11, 13);
        check(fallback != nullptr, "create falls back to a heap block after source exhaustion");
        check(CreatedObject::constructed == 2, "fallback create constructs exactly once");
        if (fallback != nullptr)
        {
            check(fallback->firstValue == 11 and fallback->secondValue == 13, "fallback create forwards arguments");
        }
        check(source.acquiredCount == 1 and source.releaseCalls == 0,
              "source exhaustion leaves the source blocks intact");
        check(not source.failNextAllocation, "fallback create consumes the source allocation attempt");
        check(allocationProbe::state().alignedAllocationCount == 1, "fallback create allocates one heap block");

        auto* recovered = arena->create<CreatedObject>(21, 34);
        check(recovered != nullptr, "create continues after a successful heap fallback");
        if (recovered != nullptr)
        {
            check(recovered->firstValue == 21 and recovered->secondValue == 34, "retry constructs the object");
        }
        check(CreatedObject::constructed == 3, "the successful retry adds one constructor call");
        check(source.acquiredCount == 1, "the fallback block serves the retry without a new source block");
        if (allocationProbe::state().alignedHistoryCount >= 1 and fallback != nullptr and recovered != nullptr)
        {
            check(pointerInBlock(fallback, arrayAt(allocationProbe::state().alignedHistory, 0).pointer, 1024) and
                      pointerInBlock(recovered, arrayAt(allocationProbe::state().alignedHistory, 0).pointer, 1024),
                  "both created objects live in the heap fallback block");
        }

        object->~CreatedObject();
        if (fallback != nullptr)
        {
            fallback->~CreatedObject();
        }
        if (recovered != nullptr)
        {
            recovered->~CreatedObject();
        }
        check(CreatedObject::destroyed == 3, "caller explicitly destroys created objects");
    }

    check(returnsEveryBlockOnce(source), "final release returns all blocks after created objects");
    check(allocationProbe::state().alignedDeallocationCount == 1,
          "heap fallback block is deallocated after created objects");
}

void testArenaCreateArray()
{
    allocationProbe::reset();
    CreatedObject::constructed = 0;
    CreatedObject::destroyed   = 0;
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "array test arena is created");
        if (not arena)
        {
            return;
        }

        auto* marker = arena->allocate(1, 1);
        check(marker != nullptr, "array setup allocation succeeds");
        if (marker == nullptr)
        {
            return;
        }

        const std::size_t allocateCallsBeforeZero = source.allocateCalls;
        check(arena->createArray<CreatedObject>(0) == nullptr, "createArray(0) returns nullptr");
        check(source.allocateCalls == allocateCallsBeforeZero, "createArray(0) does not call the source");
        auto* afterZero = arena->allocate(1, 1);
        check(afterZero == marker + 1, "createArray(0) leaves the bump position unchanged");

        const std::size_t allocateCallsBeforeOverflow = source.allocateCalls;
        const auto        tooMany = (std::numeric_limits<std::size_t>::max() / sizeof(CreatedObject)) + 1;
        check(arena->createArray<CreatedObject>(tooMany) == nullptr, "array size overflow returns nullptr");
        check(source.allocateCalls == allocateCallsBeforeOverflow, "array size overflow does not call the source");
        auto* afterOverflow = arena->allocate(1, 1);
        check(afterOverflow == afterZero + 1, "array size overflow leaves the bump position unchanged");
        check(CreatedObject::constructed == 0, "rejected arrays construct no elements");

        auto* values = arena->createArray<CreatedObject>(3);
        check(values != nullptr, "createArray constructs an array of objects");
        if (values == nullptr)
        {
            return;
        }
        check(CreatedObject::constructed == 3 and CreatedObject::destroyed == 0,
              "createArray constructs exactly count elements");
        check(isAligned(values, alignof(CreatedObject)), "createArray returns properly aligned storage");
        check(pointerInBlock(values, arrayAt(source.acquired, 0), 1024), "array lies in arena storage");
        check(values[0].firstValue == 0 and values[1].firstValue == 0 and values[2].firstValue == 0,
              "array elements are value-initialized");
        check(reinterpret_cast<std::uintptr_t>(values + 1) - reinterpret_cast<std::uintptr_t>(values) ==
                  sizeof(CreatedObject),
              "array elements are contiguous");

        const std::size_t used      = offsetInBlock(arrayAt(source.acquired, 0), values) + (3 * sizeof(CreatedObject));
        const std::size_t remaining = 1024 - used;
        if (remaining > 0)
        {
            check(arena->allocate(remaining, 1) != nullptr, "array failure setup can exhaust the home block");
        }

        source.failNextAllocation = true;
        auto* fallback            = arena->createArray<CreatedObject>(2);
        check(fallback != nullptr, "createArray falls back to a heap block after source exhaustion");
        check(CreatedObject::constructed == 5, "fallback createArray constructs its two elements");
        check(source.acquiredCount == 1 and source.releaseCalls == 0,
              "source exhaustion leaves the source blocks intact");
        check(allocationProbe::state().alignedAllocationCount == 1, "fallback createArray allocates one heap block");
        if (allocationProbe::state().alignedHistoryCount >= 1 and fallback != nullptr)
        {
            check(pointerInBlock(fallback, arrayAt(allocationProbe::state().alignedHistory, 0).pointer, 1024),
                  "fallback array lies in the heap fallback block");
        }

        auto* recovered = arena->createArray<CreatedObject>(2);
        check(recovered != nullptr, "createArray continues after the heap fallback");
        if (recovered != nullptr and allocationProbe::state().alignedHistoryCount >= 1)
        {
            check(pointerInBlock(recovered, arrayAt(allocationProbe::state().alignedHistory, 0).pointer, 1024),
                  "recovered array stays in the heap fallback block");
        }
        check(CreatedObject::constructed == 7, "recovered array adds exactly two constructions");
        check(source.acquiredCount == 1, "the fallback block serves the retry without a new source block");

        for (std::size_t index = 0; index < 3; ++index)
        {
            values[index].~CreatedObject();
        }
        if (fallback != nullptr)
        {
            for (std::size_t index = 0; index < 2; ++index)
            {
                fallback[index].~CreatedObject();
            }
        }
        if (recovered != nullptr)
        {
            for (std::size_t index = 0; index < 2; ++index)
            {
                recovered[index].~CreatedObject();
            }
        }
        check(CreatedObject::destroyed == 7, "caller explicitly destroys created array elements");
    }

    check(returnsEveryBlockOnce(source), "final release returns all blocks after created arrays");
    check(allocationProbe::state().alignedDeallocationCount == 1,
          "heap fallback block is deallocated after created arrays");
}

void testArenaCreateArrayValueInitializes()
{
    RecordingSource source(512, 64);
    for (auto& block : source.storage)
    {
        block.fill(std::byte {0xA5});
    }

    Ptr<Arena> arena = Arena::create(source);
    check(static_cast<bool>(arena), "value-init array test arena is created");
    if (not arena)
    {
        return;
    }

    auto* values = arena->createArray<PlainAggregate>(2);
    check(values != nullptr, "aggregate array creation succeeds");
    if (values != nullptr)
    {
        check(values[0].firstValue == 0 and values[0].secondValue == 0 and values[1].firstValue == 0 and
                  values[1].secondValue == 0,
              "createArray value-initializes a plain aggregate instead of leaving prior bytes");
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
            Ptr<Arena> arena = Arena::create(blockSource);
            check(static_cast<bool>(arena), "BlockAllocator satisfies BlockSource at runtime");
            if (arena)
            {
                auto* storage = arena->allocate(8, 8);
                check(storage != nullptr, "arena backed by BlockAllocator serves allocations");
            }
        }
        check(allocationProbe::state().alignedDeallocationCount == 0,
              "arena release returns blocks to the live BlockAllocator without deleting chunks");
        check(allocationProbe::state().alignedAllocationCount == 1, "BlockAllocator supplied a chunk for the arena");
    }
    check(allocationProbe::state().alignedDeallocationCount == 1, "BlockAllocator destroys its chunk afterwards");
}

void testArenaFallbackFailureLeavesArenaUsable()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "fallback-failure test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "fallback-failure setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }
        *first                        = std::byte {0x5A};
        const std::size_t offset0     = offsetInBlock(arrayAt(source.acquired, 0), first);
        const std::size_t requestSize = 1024 - offset0;
        check(requestSize <= 1024 - sizeof(yautils::allocators::details::ArenaBlockHeader),
              "fallback-failure setup request fits a fresh regular block");

        source.failNextAllocation                                   = true;
        allocationProbe::state().alignedAllocationFailuresRemaining = 1;

        auto* failed = arena->allocate(requestSize, 1);
        check(failed == nullptr, "allocation fails when the source and the regular heap fallback fail");
        check(source.allocateCalls == 2, "the source is asked exactly once before the heap fallback");
        check(source.acquiredCount == 1 and source.releaseCalls == 0, "failed growth adds no source block");
        check(allocationProbe::state().alignedAllocationAttempts == 1,
              "only the regular-size heap fallback is attempted after source exhaustion");
        check(allocationProbe::state().alignedAllocationCount == 0, "a failed heap fallback records no heap block");
        check(first[0] == std::byte {0x5A}, "existing allocation stays intact after a failed fallback");

        auto* small = arena->allocate(1, 1);
        check(small == first + 1, "failed fallback leaves the bump position unchanged");

        auto* recovered = arena->allocate(requestSize, 1);
        check(recovered != nullptr, "allocation succeeds after the source recovers");
        check(source.acquiredCount == 2, "recovered allocation adds one source block");
    }

    check(returnsEveryBlockOnce(source), "failed fallback leaves source ownership intact");
}

void testArenaDedicatedBlockRelease()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "dedicated-release test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "dedicated-release setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }

        constexpr std::size_t headerBytes = sizeof(yautils::allocators::details::ArenaBlockHeader);
        auto*                 dedicated   = arena->allocate(1024 - headerBytes + 1, 1);
        check(dedicated != nullptr, "dedicated allocation for the release test succeeds");
        check(allocationProbe::state().alignedAllocationCount == 1, "dedicated release setup uses one heap block");

        arena->reset();
        check(allocationProbe::state().alignedDeallocationCount == 1,
              "reset deallocates the dedicated block exactly once");
        check(source.releaseCalls == 0, "reset does not pass the dedicated block to the source");

        auto* rewound = arena->allocate(1, 1);
        check(rewound == first, "reset restores the home bump after a dedicated block");
        auto* dedicatedAgain = arena->allocate(1024 - headerBytes + 1, 1);
        check(dedicatedAgain != nullptr and allocationProbe::state().alignedAllocationCount == 2,
              "a dedicated allocation works again after reset");
    }

    check(returnsEveryBlockOnce(source), "dedicated-release test returns its source block once");
    check(allocationProbe::state().alignedDeallocationCount == 2,
          "the last owner deallocates the second dedicated block");
}

void testArenaDedicatedAlignmentBeyondBlockAlignment()
{
    allocationProbe::reset();
    RecordingSource source(1024, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "over-aligned dedicated test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "over-aligned dedicated setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }

        auto* overAligned = arena->allocate(1, 4096);
        check(overAligned != nullptr, "alignment beyond blockAlignment is served by a dedicated block");
        if (overAligned != nullptr)
        {
            check(isAligned(overAligned, 4096), "over-aligned dedicated storage satisfies the requested alignment");
        }
        check(source.allocateCalls == 1, "over-aligned dedicated request does not call the source");
        if (allocationProbe::state().alignedHistoryCount >= 1)
        {
            check(arrayAt(allocationProbe::state().alignedHistory, 0).alignment == 4096,
                  "over-aligned dedicated allocation requests 4096-byte alignment");
        }

        auto* after = arena->allocate(1, 1);
        check(after == first + 1, "over-aligned dedicated block leaves the bump position unchanged");
    }

    check(returnsEveryBlockOnce(source), "over-aligned dedicated test returns its source block once");
    check(allocationProbe::state().alignedDeallocationCount == 1, "over-aligned dedicated block is deallocated once");
}

void testArenaOverflowingRequestLeavesStateUnchanged()
{
    allocationProbe::reset();
    RecordingSource source(512, 64);
    {
        Ptr<Arena> arena = Arena::create(source);
        check(static_cast<bool>(arena), "overflow-request test arena is created");
        if (not arena)
        {
            return;
        }

        auto* first = arena->allocate(1, 1);
        check(first != nullptr, "overflow-request setup allocation succeeds");
        if (first == nullptr)
        {
            return;
        }

        const std::size_t attemptsBefore = allocationProbe::state().alignedAllocationAttempts;
        auto*             overflowed     = arena->allocate(std::numeric_limits<std::size_t>::max(), 1);
        check(overflowed == nullptr, "an unrepresentable allocation size returns nullptr");
        check(allocationProbe::state().alignedAllocationAttempts == attemptsBefore,
              "an unrepresentable allocation size does not attempt heap allocation");
        check(source.allocateCalls == 1, "an unrepresentable allocation size does not call the source");

        auto* after = arena->allocate(1, 1);
        check(after == first + 1, "an unrepresentable allocation size leaves the bump position unchanged");
    }

    check(returnsEveryBlockOnce(source), "overflow-request arena returns its source block once");
}

}  // namespace

void runArenaTests()
{
    testArenaCreationAndGeometry();
    testArenaCreationFailures();
    testArenaAllocationSemantics();
    testArenaGrowthAndAbandonedTail();
    testArenaOversizedRequestUsesDedicatedBlock();
    testArenaOversizedAlignedRequestUsesDedicatedBlock();
    testArenaSourceFailureFallsBackToHeapBlock();
    testArenaFallbackFailureLeavesArenaUsable();
    testArenaDedicatedBlockRelease();
    testArenaDedicatedAlignmentBeyondBlockAlignment();
    testArenaOverflowingRequestLeavesStateUnchanged();
    testArenaOwnershipAndExactReturn();
    testArenaDefaultSource();
    testArenaDefaultSourceFailure();
    testArenaDoesNotRunUserDestructors();
    testArenaReset();
    testArenaResetThenGrowAgain();
    testArenaCreateObject();
    testArenaCreateArray();
    testArenaCreateArrayValueInitializes();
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
    Ptr<Arena>      arenaValue = Arena::create(source);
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

using ArenaRefCountedBase = yautils::intrusive::RefCounted<Arena, yautils::allocators::details::ArenaDeleter>;
static_assert(std::derived_from<Arena, ArenaRefCountedBase>);
static_assert(std::is_class_v<Arena>);
static_assert(not std::is_copy_constructible_v<Arena>);
static_assert(not std::is_move_constructible_v<Arena>);
static_assert(noexcept(std::declval<Arena&>().allocate(1)));
static_assert(noexcept(std::declval<Arena&>().allocate(1, alignof(std::max_align_t))));
static_assert(noexcept(std::declval<const Arena&>().addRef()));
static_assert(noexcept(std::declval<const Arena&>().release()));
static_assert(noexcept(Arena::create(std::declval<RecordingSource&>())));
static_assert(noexcept(Arena::create()));
