#include "yautils/allocators/blockAllocator.hpp"

#include <cstddef>
#include <limits>

using OverflowAllocator = yautils::allocators::BlockAllocator<std::numeric_limits<std::size_t>::max() - 7, 8, 2>;

void instantiate()
{
    OverflowAllocator allocator;
    static_cast<void>(allocator);
}
