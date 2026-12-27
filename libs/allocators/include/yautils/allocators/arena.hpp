#ifndef YautilsAllocatorsArenaHpp
#define YautilsAllocatorsArenaHpp

#include <algorithm>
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
    std::size_t heapAlignment = 0;
};

using AllocateBlockFunction = void* (*)(void*) noexcept;
using ReleaseBlockFunction  = void (*)(void*, void*) noexcept;

struct ArenaGeometry
{
    std::size_t blockSize      = 0;
    std::size_t blockAlignment = 0;
};

struct ArenaSource
{
    void*                 context       = nullptr;
    AllocateBlockFunction allocateBlock = nullptr;
    ReleaseBlockFunction  releaseBlock  = nullptr;
};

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

// Preconditions: geometry.blockSize >= sizeof(ArenaBlockHeader) and geometry.blockAlignment is a non-zero power of two.
inline std::byte* alignedBlockPayload(std::byte*           base,
                                      const ArenaGeometry& geometry,
                                      std::size_t          alignment,
                                      std::size_t          size) noexcept
{
    if ((reinterpret_cast<std::uintptr_t>(base) & (geometry.blockAlignment - 1)) != 0)
    {
        return nullptr;
    }

    constexpr std::size_t headerBytes        = sizeof(ArenaBlockHeader);
    const std::size_t     afterHeader        = geometry.blockSize - headerBytes;
    const auto            afterHeaderAddress = reinterpret_cast<std::uintptr_t>(base) + headerBytes;
    const std::size_t     padding            = alignmentPadding(afterHeaderAddress, alignment);
    if (padding > afterHeader or size > afterHeader - padding)
    {
        return nullptr;
    }
    return base + headerBytes + padding;
}

inline void releaseArenaBlock(const ArenaSource& source, ArenaBlockHeader* blockHeader) noexcept
{
    if (blockHeader->heapAlignment != 0)
    {
        ::operator delete(static_cast<void*>(blockHeader), std::align_val_t {blockHeader->heapAlignment});
        return;
    }
    source.releaseBlock(source.context, blockHeader);
}

inline Arena* createArena(ArenaGeometry geometry, const ArenaSource& source) noexcept;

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
    using Geometry = details::ArenaGeometry;
    using Source   = details::ArenaSource;

    friend struct details::ArenaDeleter;

    friend Arena* details::createArena(Geometry geometry, const Source& source) noexcept;

    Arena(Geometry geometry, std::byte* cursor, std::byte* end, const Source& source) noexcept
        : cursor(cursor)
        , end(end)
        , geometry(geometry)
        , source(source)
    {
    }

    [[nodiscard]] std::byte* growAndAllocate(std::size_t size, std::size_t alignment) noexcept;
    [[nodiscard]] std::byte* allocateDedicated(std::size_t size, std::size_t alignment) noexcept;
    [[nodiscard]] std::byte* allocateHeapFallback(std::size_t size, std::size_t alignment) noexcept;

    std::byte*                                 cursor = nullptr;
    std::byte*                                 end    = nullptr;
    intrusive::List<details::ArenaBlockHeader> blocks;
    Geometry                                   geometry;
    Source                                     source;
};

inline Arena* details::createArena(ArenaGeometry geometry, const ArenaSource& source) noexcept
{
    if (geometry.blockSize == 0 or not std::has_single_bit(geometry.blockAlignment) or
        geometry.blockAlignment < alignof(void*) or source.allocateBlock == nullptr or source.releaseBlock == nullptr)
    {
        return nullptr;
    }

    constexpr std::size_t headerBytes = sizeof(ArenaBlockHeader);
    if (geometry.blockSize < headerBytes)
    {
        return nullptr;
    }
    const std::size_t afterHeader  = geometry.blockSize - headerBytes;
    const std::size_t worstPadding = worstFirstBlockPadding(headerBytes, geometry.blockAlignment, alignof(Arena));
    if (afterHeader < worstPadding or afterHeader - worstPadding < sizeof(Arena))
    {
        return nullptr;
    }

    void* block = source.allocateBlock(source.context);
    if (block == nullptr)
    {
        return nullptr;
    }

    auto* base         = static_cast<std::byte*>(block);
    auto* arenaAddress = alignedBlockPayload(base, geometry, alignof(Arena), sizeof(Arena));
    if (arenaAddress == nullptr)
    {
        source.releaseBlock(source.context, block);
        return nullptr;
    }

    auto* blockHeader = ::new(base) ArenaBlockHeader();
    auto* arena = ::new(arenaAddress) Arena(geometry, arenaAddress + sizeof(Arena), base + geometry.blockSize, source);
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
        details::releaseArenaBlock(source, blockHeader);
    }

    cursor = reinterpret_cast<std::byte*>(this) + sizeof(Arena);
    end    = reinterpret_cast<std::byte*>(blocks.back()) + geometry.blockSize;
}

inline std::byte* Arena::growAndAllocate(std::size_t size, std::size_t alignment) noexcept
{
    constexpr std::size_t headerBytes = sizeof(details::ArenaBlockHeader);
    const std::size_t     afterHeader = geometry.blockSize - headerBytes;
    const std::size_t worstPadding = details::worstFirstBlockPadding(headerBytes, geometry.blockAlignment, alignment);

    if (worstPadding > afterHeader)
    {
        return allocateDedicated(size, alignment);
    }
    if (size > afterHeader - worstPadding)
    {
        return allocateDedicated(size, alignment);
    }

    void* block = source.allocateBlock(source.context);
    if (block == nullptr)
    {
        return allocateHeapFallback(size, alignment);
    }

    auto* base   = static_cast<std::byte*>(block);
    auto* result = details::alignedBlockPayload(base, geometry, alignment, size);
    if (result == nullptr)
    {
        std::terminate();
    }

    auto* blockHeader = ::new(base) details::ArenaBlockHeader();
    blocks.pushFront(blockHeader);
    cursor = result + size;
    end    = base + geometry.blockSize;
    return result;
}

inline std::byte* Arena::allocateHeapFallback(std::size_t size, std::size_t alignment) noexcept
{
    const std::size_t heapAlignment = std::max(geometry.blockAlignment, alignof(std::max_align_t));
    auto*             base =
        static_cast<std::byte*>(::operator new(geometry.blockSize, std::align_val_t {heapAlignment}, std::nothrow));
    if (base == nullptr)
    {
        return allocateDedicated(size, alignment);
    }

    auto* result = details::alignedBlockPayload(base, geometry, alignment, size);
    if (result == nullptr)
    {
        ::operator delete(base, std::align_val_t {heapAlignment});
        return allocateDedicated(size, alignment);
    }

    auto* blockHeader          = ::new(static_cast<void*>(base)) details::ArenaBlockHeader();
    blockHeader->heapAlignment = heapAlignment;
    blocks.pushFront(blockHeader);
    cursor = result + size;
    end    = base + geometry.blockSize;
    return result;
}

inline std::byte* Arena::allocateDedicated(std::size_t size, std::size_t alignment) noexcept
{
    constexpr std::size_t headerBytes   = sizeof(details::ArenaBlockHeader);
    const std::size_t     usedAlignment = std::max(alignment, alignof(std::max_align_t));
    const std::size_t     padding       = details::alignmentPadding(headerBytes, usedAlignment);

    if (padding > std::numeric_limits<std::size_t>::max() - headerBytes)
    {
        return nullptr;
    }
    const std::size_t overhead = headerBytes + padding;
    if (size > std::numeric_limits<std::size_t>::max() - overhead)
    {
        return nullptr;
    }
    const std::size_t totalBytes = overhead + size;

    auto* base = static_cast<std::byte*>(::operator new(totalBytes, std::align_val_t {usedAlignment}, std::nothrow));
    if (base == nullptr)
    {
        return nullptr;
    }

    auto* blockHeader          = ::new(static_cast<void*>(base)) details::ArenaBlockHeader();
    blockHeader->heapAlignment = usedAlignment;
    blocks.pushFront(blockHeader);
    return base + overhead;
}

inline void details::ArenaDeleter::operator()(Arena* arena) const noexcept
{
    const auto operations      = arena->source;
    auto       remainingBlocks = std::move(arena->blocks);
    arena->~Arena();
    while (auto* blockHeader = remainingBlocks.popFront())
    {
        details::releaseArenaBlock(operations, blockHeader);
    }
}

template <BlockSource SourceT>
[[nodiscard]] intrusive::Ptr<Arena> makeArena(SourceT& source) noexcept
{
    return intrusive::Ptr<Arena>(details::createArena(
        details::ArenaGeometry {
            .blockSize      = static_cast<std::size_t>(source.blockSize()),
            .blockAlignment = static_cast<std::size_t>(source.blockAlignment()),
        },
        details::ArenaSource {
            .context       = &source,
            .allocateBlock = &details::allocateBlockFromSource<SourceT>,
            .releaseBlock  = &details::releaseBlockToSource<SourceT>,
        }));
}

[[nodiscard]] inline intrusive::Ptr<Arena> makeArena() noexcept
{
    return intrusive::Ptr<Arena>(details::createArena(
        details::ArenaGeometry {.blockSize = defaultArenaBlockSize, .blockAlignment = defaultArenaBlockSize},
        details::ArenaSource {
            .context       = nullptr,
            .allocateBlock = &details::allocateDefaultArenaBlock,
            .releaseBlock  = &details::releaseDefaultArenaBlock,
        }));
}
}  // namespace yautils::allocators

#endif
