#include <yautils/allocators/arena.hpp>

bool allocateArenaFromSecondTranslationUnit() noexcept
{
    auto arena = yautils::allocators::Arena::create();
    return arena and arena->allocate(1) != nullptr;
}
