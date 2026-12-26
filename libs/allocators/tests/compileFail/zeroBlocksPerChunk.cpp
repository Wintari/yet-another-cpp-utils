#include <yautils/allocators/blockAllocator.hpp>

#include <cstddef>

void instantiate()
{
    yautils::allocators::BlockAllocator<16, alignof(void*), 0> allocator;
    static_cast<void>(allocator);
}
