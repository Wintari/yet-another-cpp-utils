#ifndef YautilsReflectHpp
#define YautilsReflectHpp

#include <cstddef>
#include <exception>
#include <tuple>
#include <type_traits>
#include <utility>

#include <yautils/details/reflectFields.hpp>

#ifndef YAUTILS_REFLECT_MAX_FIELDS
    #error "yautils reflect requires YAUTILS_REFLECT_MAX_FIELDS; link the yautils::reflect CMake target"
#endif

namespace yautils
{
inline constexpr std::size_t maxFields = YAUTILS_REFLECT_MAX_FIELDS;

#undef YAUTILS_REFLECT_MAX_FIELDS

namespace details
{
struct AnyValue
{
    template <typename TargetT>
    constexpr operator TargetT() const noexcept
    {
        std::terminate();
    }
};

template <typename BodyT>
concept AggregateBody = std::is_class_v<std::remove_cvref_t<BodyT>> and std::is_aggregate_v<std::remove_cvref_t<BodyT>>;

template <typename BodyT, std::size_t count>
consteval bool canInitializeWithFields() noexcept
{
    return []<std::size_t... indices>(std::index_sequence<indices...>)
    {
        return requires { BodyT {((void)indices, AnyValue {})...}; };
    }(std::make_index_sequence<count> {});
}

// Searches [low, high): low is known initializable, high is a known-invalid exclusive sentinel.
template <typename BodyT, std::size_t low, std::size_t high>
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
template <typename BodyT, std::size_t count>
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

template <typename BodyT>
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

template <typename BodyT, std::size_t count>
consteval bool fieldCountExceedsLimit() noexcept
{
    if constexpr (count <= maxFields)
    {
        return false;
    }
    else
    {
        return canInitializeWithFields<BodyT, maxFields + 1>();
    }
}

template <typename TupleT>
inline constexpr bool fieldsTupleContainsArray = true;

template <typename... FieldRefsT>
inline constexpr bool fieldsTupleContainsArray<std::tuple<FieldRefsT...>> =
    (std::is_array_v<std::remove_reference_t<FieldRefsT>> or ...);

template <typename BodyT, std::size_t count>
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

template <typename BodyT>
struct BodyInfo
{
    using Body = std::remove_cvref_t<BodyT>;

    static constexpr bool        isClassAggregate = std::is_class_v<Body> and std::is_aggregate_v<Body>;
    static constexpr std::size_t count            = fieldsCountImpl<Body>();
    static constexpr bool        exceedsLimit     = fieldCountExceedsLimit<Body, count>();
    static constexpr bool        emptyOrProbeable = count != 0 or std::is_empty_v<Body>;
    static constexpr bool        supportedShape   = fieldsAreSupported<Body, count>();
};

template <typename TupleT>
struct FieldsTupleOf;

template <typename... FieldRefsT>
struct FieldsTupleOf<std::tuple<FieldRefsT...>>
{
    using Type = std::tuple<std::remove_cvref_t<FieldRefsT>...>;
};

}  // namespace details

template <typename BodyT>
requires details::AggregateBody<BodyT>
[[nodiscard]] consteval std::size_t fieldsCount() noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    using Info = details::BodyInfo<Body>;
    static_assert(Info::isClassAggregate, "yautils::fieldsCount requires a non-union class aggregate type");
    static_assert(
        Info::count <= maxFields or Info::exceedsLimit,
        "yautils::fieldsCount could not determine the field count: the aggregate may have more than maxFields "
        "fields or a field that cannot be probed (for example, a reference field)");
    static_assert(not Info::exceedsLimit,
                  "yautils::fieldsCount supports at most maxFields fields; configure CPP_UTILS_REFLECT_MAX_FIELDS");
    static_assert(Info::emptyOrProbeable,
                  "yautils::fieldsCount found zero fields for a non-empty aggregate; its first field cannot be probed");
    static_assert(Info::supportedShape,
                  "yautils::fieldsCount requires a supported simple aggregate without base classes, arrays, "
                  "references or bit-fields");
    return Info::count;
}

template <typename BodyT>
requires details::AggregateBody<BodyT>
[[nodiscard]] constexpr auto fields(BodyT&& body) noexcept
{
    using Body           = std::remove_cvref_t<BodyT>;
    constexpr auto count = fieldsCount<Body>();
    return details::fieldsImpl<BodyT>(std::forward<BodyT>(body), std::integral_constant<std::size_t, count> {});
}

template <typename BodyT>
requires details::AggregateBody<BodyT>
using FieldsTuple = details::FieldsTupleOf<decltype(fields(std::declval<BodyT&>()))>::Type;

template <std::size_t index, typename BodyT>
requires details::AggregateBody<BodyT> and (index < fieldsCount<std::remove_cvref_t<BodyT>>())
[[nodiscard]] constexpr decltype(auto) getField(BodyT&& body) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(index < fieldsCount<Body>(), "yautils::getField index is out of range");
    return std::get<index>(fields(std::forward<BodyT>(body)));
}

template <std::size_t index, typename BodyT>
requires details::AggregateBody<BodyT> and (index < fieldsCount<std::remove_cvref_t<BodyT>>())
using FieldType = std::remove_cvref_t<decltype(getField<index>(std::declval<BodyT&>()))>;

template <typename BodyT, typename VisitorT>
requires details::AggregateBody<BodyT>
constexpr decltype(auto) forEachField(BodyT&& body, VisitorT&& visitor) noexcept
{
    return std::apply(std::forward<VisitorT>(visitor), fields(std::forward<BodyT>(body)));
}

template <typename BodyT, typename VisitorT>
requires details::AggregateBody<BodyT>
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): the visitor is intentionally invoked as an lvalue
constexpr void forEachFieldIndex(VisitorT&& visitor) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    [&]<std::size_t... indices>(std::index_sequence<indices...>)
    {
        (static_cast<void>(visitor(std::integral_constant<std::size_t, indices> {})), ...);
    }(std::make_index_sequence<fieldsCount<Body>()> {});
}

}  // namespace yautils

#endif
