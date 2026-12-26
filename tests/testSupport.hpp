#ifndef YautilsTestsTestSupportHpp
#define YautilsTestsTestSupportHpp

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

namespace testSupport
{
template <typename ValueT, std::size_t count>
[[nodiscard]] ValueT& arrayAt(std::array<ValueT, count>& values, std::size_t index) noexcept
{
    return *(values.begin() + static_cast<std::ptrdiff_t>(index));
}

template <typename ValueT, std::size_t count>
[[nodiscard]] const ValueT& arrayAt(const std::array<ValueT, count>& values, std::size_t index) noexcept
{
    return *(values.begin() + static_cast<std::ptrdiff_t>(index));
}

inline bool isAligned(const void* pointer, std::size_t alignment) noexcept
{
    return (reinterpret_cast<std::uintptr_t>(pointer) & (alignment - 1)) == 0;
}

inline int& failureCount() noexcept
{
    static int count = 0;
    return count;
}

inline void check(bool condition, const char* what)
{
    if (not condition)
    {
        std::cerr << "FAIL: " << what << "\n";
        ++failureCount();
    }
}
}  // namespace testSupport

#endif
