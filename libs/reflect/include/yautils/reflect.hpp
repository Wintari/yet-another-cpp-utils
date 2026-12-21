#ifndef YautilsReflectHpp
#define YautilsReflectHpp

#include <cstddef>
#include <exception>
#include <tuple>
#include <type_traits>
#include <utility>

namespace yautils::reflect
{
namespace detail
{
struct AnyValue
{
    template <class TargetT>
    // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor): aggregate probing needs implicit conversion
    constexpr operator TargetT() const noexcept
    {
        std::terminate();
    }
};

template <class BodyT, class... ArgsT>
consteval std::size_t fieldCountImpl() noexcept
{
    if constexpr (requires { BodyT {ArgsT {}...}; } and not requires { BodyT {ArgsT {}..., AnyValue {}}; })
    {
        return sizeof...(ArgsT);
    }
    else if constexpr (sizeof...(ArgsT) >= 64)
    {
        static_assert(sizeof...(ArgsT) < 64,
                      "yautils::reflect requires a supported simple aggregate with at most 64 fields");
        return 0;
    }
    else
    {
        return fieldCountImpl<BodyT, ArgsT..., AnyValue>();
    }
}

template <std::size_t Index>
struct FieldSelector
{
    template <class... FieldsT>
    constexpr decltype(auto) operator()(FieldsT&&... fields) const noexcept
    {
        return std::get<Index>(std::forward_as_tuple(std::forward<FieldsT>(fields)...));
    }
};

template <class BodyT, class FieldT>
constexpr decltype(auto) forwardField(FieldT& field) noexcept
{
    if constexpr (std::is_lvalue_reference_v<BodyT>)
    {
        return static_cast<std::remove_reference_t<FieldT>&>(field);
    }
    else
    {
        return static_cast<std::remove_reference_t<FieldT>&&>(field);
    }
}

// Generated field visit dispatch for 0..64 fields; keep in sync with the field limit.
// clang-format off
template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 0> index) noexcept
{
    static_cast<void>(std::forward<BodyT>(body));
    return std::forward<VisitorT>(visitor)();
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 1> index) noexcept
{
    auto&& [field0] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 2> index) noexcept
{
    auto&& [field0, field1] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 3> index) noexcept
{
    auto&& [field0, field1, field2] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 4> index) noexcept
{
    auto&& [field0, field1, field2, field3] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 5> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 6> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 7> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 8> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 9> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 10> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 11> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 12> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 13> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 14> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 15> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 16> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 17> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 18> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 19> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 20> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 21> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 22> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 23> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 24> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 25> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 26> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 27> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 28> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 29> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 30> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 31> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 32> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 33> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 34> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 35> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 36> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 37> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 38> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 39> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 40> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 41> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 42> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 43> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 44> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 45> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 46> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 47> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 48> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 49> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 50> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 51> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 52> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 53> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 54> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 55> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 56> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 57> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55), forwardField<BodyT>(field56));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 58> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55), forwardField<BodyT>(field56), forwardField<BodyT>(field57));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 59> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55), forwardField<BodyT>(field56), forwardField<BodyT>(field57), forwardField<BodyT>(field58));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 60> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55), forwardField<BodyT>(field56), forwardField<BodyT>(field57), forwardField<BodyT>(field58), forwardField<BodyT>(field59));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 61> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59, field60] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55), forwardField<BodyT>(field56), forwardField<BodyT>(field57), forwardField<BodyT>(field58), forwardField<BodyT>(field59), forwardField<BodyT>(field60));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 62> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59, field60, field61] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55), forwardField<BodyT>(field56), forwardField<BodyT>(field57), forwardField<BodyT>(field58), forwardField<BodyT>(field59), forwardField<BodyT>(field60), forwardField<BodyT>(field61));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 63> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59, field60, field61, field62] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55), forwardField<BodyT>(field56), forwardField<BodyT>(field57), forwardField<BodyT>(field58), forwardField<BodyT>(field59), forwardField<BodyT>(field60), forwardField<BodyT>(field61), forwardField<BodyT>(field62));
}

template <class VisitorT, class BodyT>
constexpr decltype(auto) visitFields(VisitorT&& visitor, BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 64> index) noexcept
{
    auto&& [field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59, field60, field61, field62, field63] = std::forward<BodyT>(body);
    return std::forward<VisitorT>(visitor)(forwardField<BodyT>(field0), forwardField<BodyT>(field1), forwardField<BodyT>(field2), forwardField<BodyT>(field3), forwardField<BodyT>(field4), forwardField<BodyT>(field5), forwardField<BodyT>(field6), forwardField<BodyT>(field7), forwardField<BodyT>(field8), forwardField<BodyT>(field9), forwardField<BodyT>(field10), forwardField<BodyT>(field11), forwardField<BodyT>(field12), forwardField<BodyT>(field13), forwardField<BodyT>(field14), forwardField<BodyT>(field15), forwardField<BodyT>(field16), forwardField<BodyT>(field17), forwardField<BodyT>(field18), forwardField<BodyT>(field19), forwardField<BodyT>(field20), forwardField<BodyT>(field21), forwardField<BodyT>(field22), forwardField<BodyT>(field23), forwardField<BodyT>(field24), forwardField<BodyT>(field25), forwardField<BodyT>(field26), forwardField<BodyT>(field27), forwardField<BodyT>(field28), forwardField<BodyT>(field29), forwardField<BodyT>(field30), forwardField<BodyT>(field31), forwardField<BodyT>(field32), forwardField<BodyT>(field33), forwardField<BodyT>(field34), forwardField<BodyT>(field35), forwardField<BodyT>(field36), forwardField<BodyT>(field37), forwardField<BodyT>(field38), forwardField<BodyT>(field39), forwardField<BodyT>(field40), forwardField<BodyT>(field41), forwardField<BodyT>(field42), forwardField<BodyT>(field43), forwardField<BodyT>(field44), forwardField<BodyT>(field45), forwardField<BodyT>(field46), forwardField<BodyT>(field47), forwardField<BodyT>(field48), forwardField<BodyT>(field49), forwardField<BodyT>(field50), forwardField<BodyT>(field51), forwardField<BodyT>(field52), forwardField<BodyT>(field53), forwardField<BodyT>(field54), forwardField<BodyT>(field55), forwardField<BodyT>(field56), forwardField<BodyT>(field57), forwardField<BodyT>(field58), forwardField<BodyT>(field59), forwardField<BodyT>(field60), forwardField<BodyT>(field61), forwardField<BodyT>(field62), forwardField<BodyT>(field63));
}

// clang-format on

struct FieldCountProbe
{
    template <class... FieldsT>
    constexpr void operator()(FieldsT&&... fields) const noexcept
    {
        static_assert((not std::is_array_v<std::remove_reference_t<FieldsT>> and ...),
                      "yautils::reflect does not support direct array fields");
        (static_cast<void>(std::forward<FieldsT>(fields)), ...);
    }
};

template <class BodyT, std::size_t Count>
concept FieldsBindable =
    requires(BodyT& body) { visitFields(FieldCountProbe {}, body, std::integral_constant<std::size_t, Count> {}); };
}  // namespace detail

template <class BodyT>
[[nodiscard]] consteval std::size_t fieldCount() noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(std::is_class_v<Body> and std::is_aggregate_v<Body>,
                  "yautils::reflect requires a non-union class aggregate type");
    constexpr auto count = detail::fieldCountImpl<Body>();
    static_assert(count <= 64, "yautils::reflect supports at most 64 fields");
    if constexpr (count <= 64)
    {
        static_assert(detail::FieldsBindable<Body, count>,
                      "yautils::reflect requires a supported simple aggregate without base classes, arrays, references "
                      "or bit-fields");
    }
    return count;
}

template <std::size_t Index, class BodyT>
[[nodiscard]] constexpr decltype(auto) get(BodyT&& body) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(std::is_class_v<Body> and std::is_aggregate_v<Body>,
                  "yautils::reflect::get requires a non-union class aggregate type");
    static_assert(Index < fieldCount<Body>(), "yautils::reflect::get index is out of range");
    return detail::visitFields(detail::FieldSelector<Index> {},
                               std::forward<BodyT>(body),
                               std::integral_constant<std::size_t, fieldCount<Body>()> {});
}

template <std::size_t Index, class BodyT>
using FieldType = std::remove_cvref_t<decltype(get<Index>(std::declval<BodyT&>()))>;

namespace detail
{
template <class BodyT, class VisitorT, std::size_t... Indices>
constexpr void forEachFieldImpl(VisitorT& visitor, [[maybe_unused]] std::index_sequence<Indices...> indices) noexcept
{
    (static_cast<void>(visitor(std::integral_constant<std::size_t, Indices> {})), ...);
}
}  // namespace detail

template <class BodyT, class VisitorT>
constexpr void forEachField(VisitorT visitor) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(std::is_class_v<Body> and std::is_aggregate_v<Body>,
                  "yautils::reflect::forEachField requires a non-union class aggregate type");
    detail::forEachFieldImpl<Body>(visitor, std::make_index_sequence<fieldCount<Body>()> {});
}
}  // namespace yautils::reflect

#endif
