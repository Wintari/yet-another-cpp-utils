#ifndef YautilsIntrusivePtrMakeHpp
#define YautilsIntrusivePtrMakeHpp

#include <new>
#include <type_traits>
#include <utility>

#include "yautils/intrusivePtr/ptr.hpp"

namespace yautils::intrusive
{
template <typename ValueT, typename... ArgumentsT>
requires details::PtrTarget<ValueT> and std::is_nothrow_constructible_v<ValueT, ArgumentsT...>
[[nodiscard]] Ptr<ValueT> make(ArgumentsT&&... arguments) noexcept
{
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
    auto* value = new(std::nothrow) ValueT(std::forward<ArgumentsT>(arguments)...);
    if (value == nullptr)
    {
        return Ptr<ValueT>();
    }
    return Ptr<ValueT>(value);
}
}  // namespace yautils::intrusive

#endif
