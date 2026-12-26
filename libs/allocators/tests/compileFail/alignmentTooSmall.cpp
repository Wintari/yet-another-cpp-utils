#include <yautils/allocators/blockAllocator.hpp>

#include <cstddef>

void instantiate()
{
    yautils::allocators::BlockAllocator<16, alignof(yautils::allocators::details::FreeBlock) / 2, 1> allocator;
    static_cast<void>(allocator);
}
