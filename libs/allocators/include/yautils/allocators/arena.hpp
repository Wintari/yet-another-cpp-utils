#ifndef YautilsAllocatorsArenaHpp
#define YautilsAllocatorsArenaHpp

#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <new>
#include <type_traits>
#include <utility>

#include <yautils/allocators/blockSource.hpp>
#include <yautils/intrusiveContainers/list.hpp>
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

namespace yautils::allocators
{
inline constexpr std::size_t defaultArenaBlockSize = 4096;

class Arena;

namespace details
{
struct ArenaBlockHeader final : intrusive::Link<ArenaBlockHeader>
{
};

using AllocateBlockFunction = void* (*)(void*) noexcept;
using ReleaseBlockFunction  = void (*)(void*, void*) noexcept;

struct ArenaDeleter
{
    void operator()(Arena* arena) const noexcept;
};

constexpr std::size_t alignmentPadding(std::size_t address, std::size_t alignment) noexcept
{
    const std::size_t remainder = address & (alignment - 1);
    return remainder == 0 ? 0 : alignment - remainder;
}

constexpr std::size_t worstFirstBlockPadding(std::size_t headerBytes,
                                             std::size_t blockAlignment,
                                             std::size_t arenaAlignment) noexcept
{
    if (arenaAlignment <= blockAlignment)
    {
        return alignmentPadding(headerBytes, arenaAlignment);
    }
    const std::size_t headerRemainder = headerBytes % blockAlignment;
    return headerRemainder == 0 ? arenaAlignment - blockAlignment : arenaAlignment - headerRemainder;
}

// Preconditions: blockSize >= sizeof(ArenaBlockHeader) and blockAlignment is a non-zero power of two.
inline std::byte* alignedBlockPayload(std::byte*  base,
                                      std::size_t blockSize,
                                      std::size_t blockAlignment,
                                      std::size_t alignment,
                                      std::size_t size) noexcept
{
    if ((reinterpret_cast<std::uintptr_t>(base) & (blockAlignment - 1)) != 0)
    {
        return nullptr;
    }

    constexpr std::size_t headerBytes        = sizeof(ArenaBlockHeader);
    const std::size_t     afterHeader        = blockSize - headerBytes;
    const auto            afterHeaderAddress = reinterpret_cast<std::uintptr_t>(base) + headerBytes;
    const std::size_t     padding            = alignmentPadding(afterHeaderAddress, alignment);
    if (padding > afterHeader or size > afterHeader - padding)
    {
        return nullptr;
    }
    return base + headerBytes + padding;
}

inline Arena* createArena(std::size_t           blockSize,
                          std::size_t           blockAlignment,
                          void*                 context,
                          AllocateBlockFunction allocateBlock,
                          ReleaseBlockFunction  releaseBlock) noexcept;

template <BlockSource SourceT>
void* allocateBlockFromSource(void* context) noexcept
{
    return static_cast<SourceT*>(context)->allocateBlock();
}

template <BlockSource SourceT>
void releaseBlockToSource(void* context, void* block) noexcept
{
    static_cast<SourceT*>(context)->releaseBlock(block);
}

inline void* allocateDefaultArenaBlock(void*) noexcept
{
    return ::operator new(defaultArenaBlockSize, std::align_val_t {defaultArenaBlockSize}, std::nothrow);
}

inline void releaseDefaultArenaBlock(void*, void* block) noexcept
{
    ::operator delete(block, std::align_val_t {defaultArenaBlockSize});
}
}  // namespace details

class Arena final : public intrusive::RefCounted<Arena, details::ArenaDeleter>
{
public:
    Arena(const Arena&)            = delete;
    Arena& operator=(const Arena&) = delete;
    Arena(Arena&&)                 = delete;
    Arena& operator=(Arena&&)      = delete;

    ~Arena() noexcept = default;

    // alignment must be a non-zero power of two; zero size and allocation failure return nullptr.
    [[nodiscard]] std::byte* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) noexcept;

    // Returns every retained block except the home block and restores the initial bump position.
    // Raw pointers returned before reset are invalid.
    void reset() noexcept;

    template <typename ValueT, typename... ArgumentsT>
    requires std::is_object_v<ValueT> and (not std::is_array_v<ValueT>) and
             std::is_nothrow_constructible_v<ValueT, ArgumentsT...>
    [[nodiscard]] ValueT* create(ArgumentsT&&... arguments) noexcept
    {
        auto* storage = allocate(sizeof(ValueT), alignof(ValueT));
        if (storage == nullptr)
        {
            return nullptr;
        }
        return ::new(static_cast<void*>(storage)) ValueT(std::forward<ArgumentsT>(arguments)...);
    }

    template <typename ValueT>
    requires std::is_object_v<ValueT> and (not std::is_array_v<ValueT>) and
             std::is_nothrow_default_constructible_v<ValueT>
    [[nodiscard]] ValueT* createArray(std::size_t count) noexcept
    {
        if (count == 0 or count > std::numeric_limits<std::size_t>::max() / sizeof(ValueT))
        {
            return nullptr;
        }

        auto* storage = allocate(count * sizeof(ValueT), alignof(ValueT));
        if (storage == nullptr)
        {
            return nullptr;
        }

        // Non-allocating placement array new creates one real ValueT[count] object;
        // CWG 2382 excludes array allocation overhead for this placement overload.
        return ::new(static_cast<void*>(storage)) ValueT[count]();
    }

private:
    friend struct details::ArenaDeleter;

    friend Arena* details::createArena(std::size_t                    blockSize,
                                       std::size_t                    blockAlignment,
                                       void*                          context,
                                       details::AllocateBlockFunction allocateBlock,
                                       details::ReleaseBlockFunction  releaseBlock) noexcept;

    struct SourceOperations
    {
        void*                          context       = nullptr;
        details::AllocateBlockFunction allocateBlock = nullptr;
        details::ReleaseBlockFunction  releaseBlock  = nullptr;
    };

    Arena(std::size_t      blockSize,
          std::size_t      blockAlignment,
          std::byte*       cursor,
          std::byte*       end,
          SourceOperations source) noexcept
        : cursor(cursor)
        , end(end)
        , blockSizeValue(blockSize)
        , blockAlignmentValue(blockAlignment)
        , sourceOperations(source)
    {
    }

    [[nodiscard]] std::byte* growAndAllocate(std::size_t size, std::size_t alignment) noexcept;

    std::byte*                                 cursor = nullptr;
    std::byte*                                 end    = nullptr;
    intrusive::List<details::ArenaBlockHeader> blocks;
    std::size_t                                blockSizeValue      = 0;
    std::size_t                                blockAlignmentValue = 0;
    SourceOperations                           sourceOperations;
};

inline Arena* details::createArena(std::size_t           blockSize,
                                   std::size_t           blockAlignment,
                                   void*                 context,
                                   AllocateBlockFunction allocateBlock,
                                   ReleaseBlockFunction  releaseBlock) noexcept
{
    if (blockSize == 0 or not std::has_single_bit(blockAlignment) or blockAlignment < alignof(void*) or
        allocateBlock == nullptr or releaseBlock == nullptr)
    {
        return nullptr;
    }

    constexpr std::size_t headerBytes = sizeof(ArenaBlockHeader);
    if (blockSize < headerBytes)
    {
        return nullptr;
    }
    const std::size_t afterHeader  = blockSize - headerBytes;
    const std::size_t worstPadding = worstFirstBlockPadding(headerBytes, blockAlignment, alignof(Arena));
    if (afterHeader < worstPadding or afterHeader - worstPadding < sizeof(Arena))
    {
        return nullptr;
    }

    void* block = allocateBlock(context);
    if (block == nullptr)
    {
        return nullptr;
    }

    auto* base         = static_cast<std::byte*>(block);
    auto* arenaAddress = alignedBlockPayload(base, blockSize, blockAlignment, alignof(Arena), sizeof(Arena));
    if (arenaAddress == nullptr)
    {
        releaseBlock(context, block);
        return nullptr;
    }

    auto* blockHeader = ::new(base) ArenaBlockHeader();
    auto* arena       = ::new(arenaAddress) Arena(
        blockSize,
        blockAlignment,
        arenaAddress + sizeof(Arena),
        base + blockSize,
        Arena::SourceOperations {.context = context, .allocateBlock = allocateBlock, .releaseBlock = releaseBlock});
    arena->blocks.pushFront(blockHeader);
    return arena;
}

inline std::byte* Arena::allocate(std::size_t size, std::size_t alignment) noexcept
{
    if (alignment == 0 or not std::has_single_bit(alignment))
    {
        std::terminate();
    }
    if (size == 0)
    {
        return nullptr;
    }

    const auto        cursorAddress = reinterpret_cast<std::uintptr_t>(cursor);
    const std::size_t padding       = details::alignmentPadding(cursorAddress, alignment);
    const auto        available     = static_cast<std::size_t>(end - cursor);
    if (padding <= available and size <= available - padding)
    {
        auto* result = cursor + padding;
        cursor       = result + size;
        return result;
    }
    return growAndAllocate(size, alignment);
}

inline void Arena::reset() noexcept
{
    while (blocks.size() > 1)
    {
        auto* blockHeader = blocks.popFront();
        sourceOperations.releaseBlock(sourceOperations.context, blockHeader);
    }

    cursor = reinterpret_cast<std::byte*>(this) + sizeof(Arena);
    end    = reinterpret_cast<std::byte*>(blocks.back()) + blockSizeValue;
}

inline std::byte* Arena::growAndAllocate(std::size_t size, std::size_t alignment) noexcept
{
    constexpr std::size_t headerBytes = sizeof(details::ArenaBlockHeader);
    if (size > blockSizeValue - headerBytes)
    {
        return nullptr;
    }

    void* block = sourceOperations.allocateBlock(sourceOperations.context);
    if (block == nullptr)
    {
        return nullptr;
    }

    auto* base   = static_cast<std::byte*>(block);
    auto* result = details::alignedBlockPayload(base, blockSizeValue, blockAlignmentValue, alignment, size);
    if (result == nullptr)
    {
        sourceOperations.releaseBlock(sourceOperations.context, block);
        return nullptr;
    }

    auto* blockHeader = ::new(base) details::ArenaBlockHeader();
    blocks.pushFront(blockHeader);
    cursor = result + size;
    end    = base + blockSizeValue;
    return result;
}

inline void details::ArenaDeleter::operator()(Arena* arena) const noexcept
{
    const auto operations      = arena->sourceOperations;
    auto       remainingBlocks = std::move(arena->blocks);
    arena->~Arena();
    while (auto* blockHeader = remainingBlocks.popFront())
    {
        operations.releaseBlock(operations.context, blockHeader);
    }
}

template <BlockSource SourceT>
[[nodiscard]] intrusive::Ptr<Arena> makeArena(SourceT& source) noexcept
{
    const auto blockSize      = static_cast<std::size_t>(source.blockSize());
    const auto blockAlignment = static_cast<std::size_t>(source.blockAlignment());
    return intrusive::Ptr<Arena>(details::createArena(blockSize,
                                                      blockAlignment,
                                                      &source,
                                                      &details::allocateBlockFromSource<SourceT>,
                                                      &details::releaseBlockToSource<SourceT>));
}

[[nodiscard]] inline intrusive::Ptr<Arena> makeArena() noexcept
{
    return intrusive::Ptr<Arena>(details::createArena(defaultArenaBlockSize,
                                                      defaultArenaBlockSize,
                                                      nullptr,
                                                      &details::allocateDefaultArenaBlock,
                                                      &details::releaseDefaultArenaBlock));
}
}  // namespace yautils::allocators

#endif
