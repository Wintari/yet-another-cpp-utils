#ifndef YautilsReflectHpp
#define YautilsReflectHpp

#include <yautils/detail/reflectFields.hpp>

#include <cstddef>
#include <exception>
#include <tuple>
#include <type_traits>
#include <utility>

#ifndef YAUTILS_REFLECT_MAX_FIELDS
    #error "yautils::reflect requires YAUTILS_REFLECT_MAX_FIELDS; link the cpp_utils::reflect CMake target"
#endif

namespace yautils::reflect
{
inline constexpr std::size_t maxFields = YAUTILS_REFLECT_MAX_FIELDS;

#undef YAUTILS_REFLECT_MAX_FIELDS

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

template <class BodyT, std::size_t... indices>
consteval bool canInitializeWithFields(std::index_sequence<indices...>) noexcept
{
    return requires { BodyT {((void)indices, AnyValue {})...}; };
}

template <class BodyT, std::size_t count>
consteval bool canInitializeWithFields() noexcept
{
    return canInitializeWithFields<BodyT>(std::make_index_sequence<count> {});
}

// Searches [low, high): low is known initializable, high is a known-invalid exclusive sentinel.
template <class BodyT, std::size_t low, std::size_t high>
consteval std::size_t fieldsCountSearch() noexcept
{
    static_assert(low < high);
    if constexpr (low + 1 == high)
    {
        return low;
    }
    else
    {
        constexpr auto middle = low + ((high - low) / 2);
        if constexpr (canInitializeWithFields<BodyT, middle>())
        {
            return fieldsCountSearch<BodyT, middle, high>();
        }
        else
        {
            return fieldsCountSearch<BodyT, low, middle>();
        }
    }
}

// Fallback for a non-default-constructible aggregate field: canInitializeWithFields<BodyT, 0>() is false, so the
// binary-search invariant does not hold and the first valid count has to be found linearly.
template <class BodyT, std::size_t count>
consteval std::size_t fieldsCountLinear() noexcept
{
    if constexpr (canInitializeWithFields<BodyT, count>() and not canInitializeWithFields<BodyT, count + 1>())
    {
        return count;
    }
    else if constexpr (count < maxFields)
    {
        return fieldsCountLinear<BodyT, count + 1>();
    }
    else
    {
        return maxFields + 1;
    }
}

template <class BodyT>
consteval std::size_t fieldsCountImpl() noexcept
{
    if constexpr (canInitializeWithFields<BodyT, 0>())
    {
        // maxFields is still allowed; maxFields + 1 is only an overflow sentinel.
        constexpr auto overLimit = maxFields + 1;
        if constexpr (canInitializeWithFields<BodyT, overLimit>())
        {
            return overLimit;
        }
        else
        {
            return fieldsCountSearch<BodyT, 0, overLimit>();
        }
    }
    else
    {
        return fieldsCountLinear<BodyT, 1>();
    }
}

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

template <class TupleT>
inline constexpr bool fieldsTupleContainsArray = true;

template <class... FieldRefsT>
inline constexpr bool fieldsTupleContainsArray<std::tuple<FieldRefsT...>> =
    (std::is_array_v<std::remove_reference_t<FieldRefsT>> or ...);

template <class BodyT, std::size_t count>
consteval bool fieldsAreSupported() noexcept
{
    if constexpr (requires(BodyT& body) { fieldsImpl<BodyT&>(body, std::integral_constant<std::size_t, count> {}); })
    {
        using FieldsT =
            decltype(fieldsImpl<BodyT&>(std::declval<BodyT&>(), std::integral_constant<std::size_t, count> {}));
        return not fieldsTupleContainsArray<FieldsT>;
    }
    else
    {
        return false;
    }
}

template <class TupleT>
struct FieldsTupleOf;

template <class... FieldRefsT>
struct FieldsTupleOf<std::tuple<FieldRefsT...>>
{
    using Type = std::tuple<std::remove_cvref_t<FieldRefsT>...>;
};

template <class VisitorT, std::size_t... indices>
constexpr void forEachFieldIndexImpl(VisitorT& visitor, std::index_sequence<indices...>) noexcept
{
    (static_cast<void>(visitor(std::integral_constant<std::size_t, indices> {})), ...);
}

}  // namespace detail

template <class BodyT>
[[nodiscard]] consteval std::size_t fieldsCount() noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(std::is_class_v<Body> and std::is_aggregate_v<Body>,
                  "yautils::reflect requires a non-union class aggregate type");
    constexpr auto count = detail::fieldsCountImpl<Body>();
    static_assert(count <= maxFields,
                  "yautils::reflect supports at most maxFields fields; configure CPP_UTILS_REFLECT_MAX_FIELDS");
    static_assert(count != 0 or std::is_empty_v<Body>,
                  "yautils::reflect found zero fields for a non-empty aggregate; its first field cannot be probed");
    static_assert(detail::fieldsAreSupported<Body, count>(),
                  "yautils::reflect requires a supported simple aggregate without base classes, arrays, "
                  "references or bit-fields");
    return count;
}

template <class BodyT>
[[nodiscard]] constexpr auto fields(BodyT&& body) noexcept
{
    using Body           = std::remove_cvref_t<BodyT>;
    constexpr auto count = fieldsCount<Body>();
    return detail::fieldsImpl<BodyT>(std::forward<BodyT>(body), std::integral_constant<std::size_t, count> {});
}

template <class BodyT>
using FieldsTuple = detail::FieldsTupleOf<decltype(fields(std::declval<BodyT&>()))>::Type;

template <std::size_t index, class BodyT>
[[nodiscard]] constexpr decltype(auto) getField(BodyT&& body) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(index < fieldsCount<Body>(), "yautils::reflect::getField index is out of range");
    return std::get<index>(fields(std::forward<BodyT>(body)));
}

template <std::size_t index, class BodyT>
using FieldType = std::remove_cvref_t<decltype(getField<index>(std::declval<BodyT&>()))>;

template <class BodyT, class VisitorT>
constexpr decltype(auto) forEachField(BodyT&& body, VisitorT&& visitor) noexcept
{
    return std::apply(std::forward<VisitorT>(visitor), fields(std::forward<BodyT>(body)));
}

template <class BodyT, class VisitorT>
constexpr void forEachFieldIndex(VisitorT visitor) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    detail::forEachFieldIndexImpl(visitor, std::make_index_sequence<fieldsCount<Body>()> {});
}

}  // namespace yautils::reflect

#endif
