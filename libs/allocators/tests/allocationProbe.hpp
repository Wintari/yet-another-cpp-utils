#ifndef YautilsAllocatorsTestsAllocationProbeHpp
#define YautilsAllocatorsTestsAllocationProbeHpp

#include <array>
#include <cstddef>

namespace allocationProbe
{
inline constexpr std::size_t maxRecordedAlignedAllocations = 32;

struct AlignedAllocation
{
    void*       pointer   = nullptr;
    std::size_t size      = 0;
    std::size_t alignment = 0;
};

struct State
{
    std::size_t                                                  allocationCount           = 0;
    std::size_t                                                  deallocationCount         = 0;
    std::size_t                                                  alignedAllocationAttempts = 0;
    std::size_t                                                  alignedAllocationCount    = 0;
    std::size_t                                                  alignedDeallocationCount  = 0;
    std::size_t                                                  alignedHistoryCount       = 0;
    std::array<AlignedAllocation, maxRecordedAlignedAllocations> alignedHistory {};
    bool                                                         failNextAlignedAllocation          = false;
    std::size_t                                                  alignedAllocationFailuresRemaining = 0;
};

inline State& state() noexcept
{
    static State value {};
    return value;
}

inline void reset() noexcept
{
    state() = State {};
}
}  // namespace allocationProbe

#endif
