#include "yautils/allocators/blockAllocator.hpp"

void instantiate()
{
    yautils::allocators::BlockAllocator<16, 24, 1> allocator;
    static_cast<void>(allocator);
}
