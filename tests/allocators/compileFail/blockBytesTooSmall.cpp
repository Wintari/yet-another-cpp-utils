#include <yautils/allocators/blockAllocator.hpp>

#include <cstddef>

void instantiate()
{
    yautils::allocators::BlockAllocator<sizeof(yautils::allocators::details::FreeBlock) - 1, alignof(void*), 1>
        allocator;
    static_cast<void>(allocator);
}
