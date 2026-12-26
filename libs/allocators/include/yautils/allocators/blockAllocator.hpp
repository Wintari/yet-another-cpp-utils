#ifndef YautilsAllocatorsBlockAllocatorHpp
#define YautilsAllocatorsBlockAllocatorHpp

#include <bit>
#include <cstddef>
#include <limits>
#include <new>

#include <yautils/intrusiveContainers/list.hpp>

namespace yautils::allocators
{
namespace details
{
struct ChunkHeader final : intrusive::Link<ChunkHeader>
{
};

struct FreeBlock final : intrusive::Link<FreeBlock>
{
};

struct BlockAllocatorGeometry
{
    std::size_t slotStride     = 0;
    std::size_t headerOffset   = 0;
    std::size_t chunkBytes     = 0;
    std::size_t chunkAlignment = 0;
    bool        valid          = false;
};

template <std::size_t blockBytes>
inline constexpr bool blockBytesEnoughForLink = blockBytes >= sizeof(FreeBlock);

template <std::size_t alignment>
inline constexpr bool alignmentIsPowerOfTwo = std::has_single_bit(alignment);

template <std::size_t alignment>
inline constexpr bool alignmentEnoughForLink = alignment >= alignof(FreeBlock);

template <std::size_t blocksPerChunk>
inline constexpr bool blocksPerChunkIsPositive = blocksPerChunk > 0;

template <std::size_t blockBytes, std::size_t alignment, std::size_t blocksPerChunk>
inline constexpr bool blockAllocatorShapeValid =
    blockBytesEnoughForLink<blockBytes> and alignmentIsPowerOfTwo<alignment> and alignmentEnoughForLink<alignment> and
    blocksPerChunkIsPositive<blocksPerChunk>;

// Precondition: alignment is a non-zero power of two.
constexpr std::size_t alignUpChecked(std::size_t value, std::size_t alignment) noexcept
{
    const std::size_t remainder = value % alignment;
    if (remainder == 0)
    {
        return value;
    }
    const std::size_t padding = alignment - remainder;
    if (value > std::numeric_limits<std::size_t>::max() - padding)
    {
        return 0;
    }
    return value + padding;
}

template <std::size_t blockBytes, std::size_t alignment, std::size_t blocksPerChunk>
consteval BlockAllocatorGeometry makeBlockAllocatorGeometry() noexcept
{
    if constexpr (not blockAllocatorShapeValid<blockBytes, alignment, blocksPerChunk>)
    {
        return {};
    }
    else
    {
        const std::size_t slotStride = alignUpChecked(blockBytes, alignment);
        if (slotStride == 0)
        {
            return {};
        }

        const std::size_t countMinusOne = blocksPerChunk - 1;
        if (countMinusOne > (std::numeric_limits<std::size_t>::max() - blockBytes) / slotStride)
        {
            return {};
        }
        const std::size_t blockSpan = (countMinusOne * slotStride) + blockBytes;

        const std::size_t headerOffset = alignUpChecked(blockSpan, alignof(ChunkHeader));
        if (headerOffset == 0 or headerOffset > std::numeric_limits<std::size_t>::max() - sizeof(ChunkHeader))
        {
            return {};
        }
        const std::size_t chunkBytes     = headerOffset + sizeof(ChunkHeader);
        const std::size_t chunkAlignment = alignment > alignof(ChunkHeader) ? alignment : alignof(ChunkHeader);
        return BlockAllocatorGeometry {
            .slotStride     = slotStride,
            .headerOffset   = headerOffset,
            .chunkBytes     = chunkBytes,
            .chunkAlignment = chunkAlignment,
            .valid          = true,
        };
    }
}
}  // namespace details

template <std::size_t blockBytes, std::size_t alignment, std::size_t blocksPerChunk>
class BlockAllocator final
{
    static constexpr details::BlockAllocatorGeometry geometryValue =
        details::makeBlockAllocatorGeometry<blockBytes, alignment, blocksPerChunk>();

public:
    static_assert(details::blockBytesEnoughForLink<blockBytes>, "BlockAllocator blockBytes is too small");
    static_assert(details::alignmentIsPowerOfTwo<alignment>, "BlockAllocator alignment must be a power of two");
    static_assert(details::alignmentEnoughForLink<alignment>, "BlockAllocator alignment is too small");
    static_assert(details::blocksPerChunkIsPositive<blocksPerChunk>, "BlockAllocator blocksPerChunk must be positive");
    static_assert(not details::blockAllocatorShapeValid<blockBytes, alignment, blocksPerChunk> or geometryValue.valid,
                  "BlockAllocator geometry overflows std::size_t");

    BlockAllocator() noexcept = default;
    ~BlockAllocator() noexcept
    {
        while (auto* header = chunks.popFront())
        {
            auto* base = reinterpret_cast<std::byte*>(header) - geometryValue.headerOffset;
            ::operator delete(base, std::align_val_t {geometryValue.chunkAlignment});
        }
    }

    BlockAllocator(const BlockAllocator&)            = delete;
    BlockAllocator& operator=(const BlockAllocator&) = delete;
    BlockAllocator(BlockAllocator&&)                 = delete;
    BlockAllocator& operator=(BlockAllocator&&)      = delete;

    [[nodiscard]] static constexpr std::size_t blockSize() noexcept { return blockBytes; }

    [[nodiscard]] static constexpr std::size_t blockAlignment() noexcept { return alignment; }

    // Returns nullptr when the allocator cannot acquire a new chunk.
    [[nodiscard]] void* allocateBlock() noexcept
    {
        if (auto* block = freeBlocks.popFront())
        {
            return block;
        }
        return allocateFreshChunk();
    }

    // Passing nullptr is a no-op. A non-null block must belong to this allocator and must not be released twice.
    void releaseBlock(void* block) noexcept
    {
        if (block == nullptr)
        {
            return;
        }
        auto* freeBlock = ::new(block) details::FreeBlock();
        freeBlocks.pushFront(freeBlock);
    }

private:
    [[nodiscard]] void* allocateFreshChunk() noexcept
    {
        void* memory =
            ::operator new(geometryValue.chunkBytes, std::align_val_t {geometryValue.chunkAlignment}, std::nothrow);
        if (memory == nullptr)
        {
            return nullptr;
        }

        auto* header = ::new(static_cast<std::byte*>(memory) + geometryValue.headerOffset) details::ChunkHeader();
        chunks.pushFront(header);
        for (std::size_t blockIndex = 0; blockIndex < blocksPerChunk; ++blockIndex)
        {
            auto* freeBlock =
                ::new(static_cast<std::byte*>(memory) + (blockIndex * geometryValue.slotStride)) details::FreeBlock();
            freeBlocks.pushFront(freeBlock);
        }
        return freeBlocks.popFront();
    }

    intrusive::List<details::ChunkHeader> chunks;
    intrusive::List<details::FreeBlock>   freeBlocks;
};
}  // namespace yautils::allocators

#endif
