#ifndef YautilsAllocatorsBlockSourceHpp
#define YautilsAllocatorsBlockSourceHpp

#include <concepts>
#include <cstddef>

namespace yautils::allocators
{
template <typename SourceT>
concept BlockSource = requires(SourceT& source, void* block) {
                          { source.blockSize() } noexcept -> std::convertible_to<std::size_t>;
                          { source.blockAlignment() } noexcept -> std::convertible_to<std::size_t>;
                          { source.allocateBlock() } noexcept -> std::convertible_to<void*>;
                          { source.releaseBlock(block) } noexcept;
                      };
}  // namespace yautils::allocators

#endif
