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

template <class BodyT, std::size_t... Indices>
consteval bool canInitializeWithFields([[maybe_unused]] std::index_sequence<Indices...> indices) noexcept
{
    return requires { BodyT {((void)Indices, AnyValue {})...}; };
}

template <class BodyT, std::size_t Count>
consteval bool canInitializeWithFields() noexcept
{
    return detail::canInitializeWithFields<BodyT>(std::make_index_sequence<Count> {});
}

// Searches [Low, High): Low is known initializable, High is a known-invalid exclusive sentinel.
template <class BodyT, std::size_t Low, std::size_t High>
consteval std::size_t fieldsCountSearch() noexcept
{
    static_assert(Low < High);
    if constexpr (Low + 1 == High)
    {
        return Low;
    }
    else
    {
        constexpr auto middle = Low + ((High - Low) / 2);
        if constexpr (canInitializeWithFields<BodyT, middle>())
        {
            return fieldsCountSearch<BodyT, middle, High>();
        }
        else
        {
            return fieldsCountSearch<BodyT, Low, middle>();
        }
    }
}

// Fallback for aggregates that are not value-initializable from zero arguments. Such types are rare, but the old
// linear probe accepted them; keep that behavior while using binary search for the normal case.
template <class BodyT, std::size_t Count>
consteval std::size_t fieldsCountLinear() noexcept
{
    if constexpr (canInitializeWithFields<BodyT, Count>() and not canInitializeWithFields<BodyT, Count + 1>())
    {
        return Count;
    }
    else if constexpr (Count < maxFields)
    {
        return fieldsCountLinear<BodyT, Count + 1>();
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

template <class BodyT, std::size_t Count>
concept FieldsBindable =
    requires(BodyT& body) { detail::fieldsImpl<BodyT&>(body, std::integral_constant<std::size_t, Count> {}); };

template <class BodyT, std::size_t Count>
consteval bool fieldsAreSupported() noexcept
{
    if constexpr (not FieldsBindable<BodyT, Count>)
    {
        return false;
    }
    else
    {
        using FieldsT =
            decltype(detail::fieldsImpl<BodyT&>(std::declval<BodyT&>(), std::integral_constant<std::size_t, Count> {}));
        return not fieldsTupleContainsArray<FieldsT>;
    }
}

template <class BodyT>
consteval std::size_t checkedFieldsCount() noexcept
{
    static_assert(std::is_class_v<BodyT> and std::is_aggregate_v<BodyT>,
                  "yautils::reflect requires a non-union class aggregate type");
    constexpr auto count = fieldsCountImpl<BodyT>();
    static_assert(count <= maxFields,
                  "yautils::reflect supports at most maxFields fields; configure CPP_UTILS_REFLECT_MAX_FIELDS");
    static_assert(count != 0 or std::is_empty_v<BodyT>,
                  "yautils::reflect found zero fields for a non-empty aggregate; its first field cannot be probed");
    static_assert(fieldsAreSupported<BodyT, count>(),
                  "yautils::reflect requires a supported simple aggregate without base classes, arrays, "
                  "references or bit-fields");
    return count;
}

template <class TupleT>
struct FieldsTupleOf;

template <class... FieldRefsT>
struct FieldsTupleOf<std::tuple<FieldRefsT...>>
{
    using Type = std::tuple<std::remove_cvref_t<FieldRefsT>...>;
};

template <class VisitorT, std::size_t... Indices>
constexpr void forEachFieldIndexImpl(VisitorT&                                        visitor,
                                     [[maybe_unused]] std::index_sequence<Indices...> indices) noexcept
{
    (static_cast<void>(visitor(std::integral_constant<std::size_t, Indices> {})), ...);
}

}  // namespace detail

template <class BodyT>
[[nodiscard]] consteval std::size_t fieldsCount() noexcept
{
    return detail::checkedFieldsCount<std::remove_cvref_t<BodyT>>();
}

template <class BodyT>
[[nodiscard]] constexpr auto fields(BodyT&& body) noexcept
{
    using Body           = std::remove_cvref_t<BodyT>;
    constexpr auto count = detail::checkedFieldsCount<Body>();
    return detail::fieldsImpl<BodyT>(std::forward<BodyT>(body), std::integral_constant<std::size_t, count> {});
}

template <class BodyT>
using FieldsTuple = detail::FieldsTupleOf<decltype(fields(std::declval<BodyT&>()))>::Type;

template <std::size_t Index, class BodyT>
[[nodiscard]] constexpr decltype(auto) getField(BodyT&& body) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(Index < fieldsCount<Body>(), "yautils::reflect::getField index is out of range");
    return std::get<Index>(fields(std::forward<BodyT>(body)));
}

template <std::size_t Index, class BodyT>
using FieldType = std::remove_cvref_t<decltype(getField<Index>(std::declval<BodyT&>()))>;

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
