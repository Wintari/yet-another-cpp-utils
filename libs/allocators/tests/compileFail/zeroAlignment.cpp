#include "yautils/allocators/blockAllocator.hpp"

void instantiate()
{
    yautils::allocators::BlockAllocator<16, 0, 1> allocator;
    static_cast<void>(allocator);
}
