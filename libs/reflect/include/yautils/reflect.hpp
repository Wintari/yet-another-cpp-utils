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

template <class BodyT, std::size_t... Indices>
consteval bool canInitializeWithFields(std::index_sequence<Indices...> indices) noexcept
{
    static_cast<void>(indices);
    return requires { BodyT {((void)Indices, AnyValue {})...}; };
}

template <class BodyT, std::size_t Count>
consteval bool canInitializeWithFields() noexcept
{
    return detail::canInitializeWithFields<BodyT>(std::make_index_sequence<Count> {});
}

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
    else if constexpr (Count < 64)
    {
        return fieldsCountLinear<BodyT, Count + 1>();
    }
    else
    {
        return 65;
    }
}

template <class BodyT>
consteval std::size_t fieldsCountImpl() noexcept
{
    if constexpr (canInitializeWithFields<BodyT, 0>())
    {
        if constexpr (canInitializeWithFields<BodyT, 65>())
        {
            return 65;
        }
        else
        {
            return fieldsCountSearch<BodyT, 0, 65>();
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

// Generated tuple decomposition for 0..64 fields; keep in sync with the field limit.
// The FOR_EACH helper requires a C++20 __VA_OPT__-capable preprocessor (CI uses cppcheck 2.23).
// clang-format off
#define YAUTILS_REFLECT_PARENS ()
#define YAUTILS_REFLECT_EXPAND(...) YAUTILS_REFLECT_EXPAND4(YAUTILS_REFLECT_EXPAND4(YAUTILS_REFLECT_EXPAND4(YAUTILS_REFLECT_EXPAND4(__VA_ARGS__))))
#define YAUTILS_REFLECT_EXPAND4(...) YAUTILS_REFLECT_EXPAND3(YAUTILS_REFLECT_EXPAND3(YAUTILS_REFLECT_EXPAND3(YAUTILS_REFLECT_EXPAND3(__VA_ARGS__))))
#define YAUTILS_REFLECT_EXPAND3(...) YAUTILS_REFLECT_EXPAND2(YAUTILS_REFLECT_EXPAND2(YAUTILS_REFLECT_EXPAND2(YAUTILS_REFLECT_EXPAND2(__VA_ARGS__))))
#define YAUTILS_REFLECT_EXPAND2(...) YAUTILS_REFLECT_EXPAND1(YAUTILS_REFLECT_EXPAND1(YAUTILS_REFLECT_EXPAND1(YAUTILS_REFLECT_EXPAND1(__VA_ARGS__))))
#define YAUTILS_REFLECT_EXPAND1(...) __VA_ARGS__
#define YAUTILS_REFLECT_FOR_EACH(macro, ...) __VA_OPT__(YAUTILS_REFLECT_EXPAND(YAUTILS_REFLECT_FOR_EACH_HELPER(macro, __VA_ARGS__)))
#define YAUTILS_REFLECT_FOR_EACH_HELPER(macro, first, ...) macro(first) __VA_OPT__(, YAUTILS_REFLECT_FOR_EACH_AGAIN YAUTILS_REFLECT_PARENS(macro, __VA_ARGS__))
#define YAUTILS_REFLECT_FOR_EACH_AGAIN() YAUTILS_REFLECT_FOR_EACH_HELPER
#define YAUTILS_REFLECT_FIELD(field) forwardField<BodyT>(field)
#define YAUTILS_REFLECT_FIELDS_IMPL(N, ...) \
    template <class BodyT> \
    constexpr auto fieldsImpl(BodyT&& body, std::integral_constant<std::size_t, N>) noexcept \
    { \
        auto&& [__VA_ARGS__] = std::forward<BodyT>(body); \
        return std::forward_as_tuple(YAUTILS_REFLECT_FOR_EACH(YAUTILS_REFLECT_FIELD, __VA_ARGS__)); \
    }

template <class BodyT>
constexpr auto fieldsImpl(BodyT&& body, [[maybe_unused]] std::integral_constant<std::size_t, 0> index) noexcept
{
    static_cast<void>(index);
    static_cast<void>(std::forward<BodyT>(body));
    return std::forward_as_tuple();
}

YAUTILS_REFLECT_FIELDS_IMPL(1, field0)
YAUTILS_REFLECT_FIELDS_IMPL(2, field0, field1)
YAUTILS_REFLECT_FIELDS_IMPL(3, field0, field1, field2)
YAUTILS_REFLECT_FIELDS_IMPL(4, field0, field1, field2, field3)
YAUTILS_REFLECT_FIELDS_IMPL(5, field0, field1, field2, field3, field4)
YAUTILS_REFLECT_FIELDS_IMPL(6, field0, field1, field2, field3, field4, field5)
YAUTILS_REFLECT_FIELDS_IMPL(7, field0, field1, field2, field3, field4, field5, field6)
YAUTILS_REFLECT_FIELDS_IMPL(8, field0, field1, field2, field3, field4, field5, field6, field7)
YAUTILS_REFLECT_FIELDS_IMPL(9, field0, field1, field2, field3, field4, field5, field6, field7, field8)
YAUTILS_REFLECT_FIELDS_IMPL(10, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9)
YAUTILS_REFLECT_FIELDS_IMPL(11, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10)
YAUTILS_REFLECT_FIELDS_IMPL(12, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11)
YAUTILS_REFLECT_FIELDS_IMPL(13, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12)
YAUTILS_REFLECT_FIELDS_IMPL(14, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13)
YAUTILS_REFLECT_FIELDS_IMPL(15, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14)
YAUTILS_REFLECT_FIELDS_IMPL(16, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15)
YAUTILS_REFLECT_FIELDS_IMPL(17, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16)
YAUTILS_REFLECT_FIELDS_IMPL(18, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17)
YAUTILS_REFLECT_FIELDS_IMPL(19, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18)
YAUTILS_REFLECT_FIELDS_IMPL(20, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19)
YAUTILS_REFLECT_FIELDS_IMPL(21, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20)
YAUTILS_REFLECT_FIELDS_IMPL(22, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21)
YAUTILS_REFLECT_FIELDS_IMPL(23, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22)
YAUTILS_REFLECT_FIELDS_IMPL(24, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23)
YAUTILS_REFLECT_FIELDS_IMPL(25, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24)
YAUTILS_REFLECT_FIELDS_IMPL(26, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25)
YAUTILS_REFLECT_FIELDS_IMPL(27, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26)
YAUTILS_REFLECT_FIELDS_IMPL(28, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27)
YAUTILS_REFLECT_FIELDS_IMPL(29, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28)
YAUTILS_REFLECT_FIELDS_IMPL(30, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29)
YAUTILS_REFLECT_FIELDS_IMPL(31, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30)
YAUTILS_REFLECT_FIELDS_IMPL(32, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31)
YAUTILS_REFLECT_FIELDS_IMPL(33, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32)
YAUTILS_REFLECT_FIELDS_IMPL(34, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33)
YAUTILS_REFLECT_FIELDS_IMPL(35, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34)
YAUTILS_REFLECT_FIELDS_IMPL(36, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35)
YAUTILS_REFLECT_FIELDS_IMPL(37, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36)
YAUTILS_REFLECT_FIELDS_IMPL(38, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37)
YAUTILS_REFLECT_FIELDS_IMPL(39, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38)
YAUTILS_REFLECT_FIELDS_IMPL(40, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39)
YAUTILS_REFLECT_FIELDS_IMPL(41, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40)
YAUTILS_REFLECT_FIELDS_IMPL(42, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41)
YAUTILS_REFLECT_FIELDS_IMPL(43, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42)
YAUTILS_REFLECT_FIELDS_IMPL(44, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43)
YAUTILS_REFLECT_FIELDS_IMPL(45, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44)
YAUTILS_REFLECT_FIELDS_IMPL(46, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45)
YAUTILS_REFLECT_FIELDS_IMPL(47, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46)
YAUTILS_REFLECT_FIELDS_IMPL(48, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47)
YAUTILS_REFLECT_FIELDS_IMPL(49, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48)
YAUTILS_REFLECT_FIELDS_IMPL(50, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49)
YAUTILS_REFLECT_FIELDS_IMPL(51, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50)
YAUTILS_REFLECT_FIELDS_IMPL(52, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51)
YAUTILS_REFLECT_FIELDS_IMPL(53, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52)
YAUTILS_REFLECT_FIELDS_IMPL(54, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53)
YAUTILS_REFLECT_FIELDS_IMPL(55, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54)
YAUTILS_REFLECT_FIELDS_IMPL(56, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55)
YAUTILS_REFLECT_FIELDS_IMPL(57, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56)
YAUTILS_REFLECT_FIELDS_IMPL(58, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57)
YAUTILS_REFLECT_FIELDS_IMPL(59, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58)
YAUTILS_REFLECT_FIELDS_IMPL(60, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59)
YAUTILS_REFLECT_FIELDS_IMPL(61, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59, field60)
YAUTILS_REFLECT_FIELDS_IMPL(62, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59, field60, field61)
YAUTILS_REFLECT_FIELDS_IMPL(63, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59, field60, field61, field62)
YAUTILS_REFLECT_FIELDS_IMPL(64, field0, field1, field2, field3, field4, field5, field6, field7, field8, field9, field10, field11, field12, field13, field14, field15, field16, field17, field18, field19, field20, field21, field22, field23, field24, field25, field26, field27, field28, field29, field30, field31, field32, field33, field34, field35, field36, field37, field38, field39, field40, field41, field42, field43, field44, field45, field46, field47, field48, field49, field50, field51, field52, field53, field54, field55, field56, field57, field58, field59, field60, field61, field62, field63)

#undef YAUTILS_REFLECT_FIELDS_IMPL
#undef YAUTILS_REFLECT_FIELD
#undef YAUTILS_REFLECT_FOR_EACH_AGAIN
#undef YAUTILS_REFLECT_FOR_EACH_HELPER
#undef YAUTILS_REFLECT_FOR_EACH
#undef YAUTILS_REFLECT_EXPAND1
#undef YAUTILS_REFLECT_EXPAND2
#undef YAUTILS_REFLECT_EXPAND3
#undef YAUTILS_REFLECT_EXPAND4
#undef YAUTILS_REFLECT_EXPAND
#undef YAUTILS_REFLECT_PARENS
// clang-format on

template <class... FieldRefsT>
struct TupleContainsArray : std::bool_constant<(std::is_array_v<std::remove_reference_t<FieldRefsT>> or ...)>
{
};

template <class TupleT>
struct FieldsTupleContainsArray : std::true_type
{
};

template <class... FieldRefsT>
struct FieldsTupleContainsArray<std::tuple<FieldRefsT...>> : TupleContainsArray<FieldRefsT...>
{
};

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
        return not FieldsTupleContainsArray<FieldsT>::value;
    }
}

template <class BodyT>
consteval std::size_t checkedFieldsCount() noexcept
{
    static_assert(std::is_class_v<BodyT> and std::is_aggregate_v<BodyT>,
                  "yautils::reflect requires a non-union class aggregate type");
    if constexpr (not(std::is_class_v<BodyT> and std::is_aggregate_v<BodyT>))
    {
        return 0;
    }
    else
    {
        constexpr auto count = fieldsCountImpl<BodyT>();
        static_assert(count <= 64, "yautils::reflect supports at most 64 fields");
        if constexpr (count == 0)
        {
            static_assert(
                std::is_empty_v<BodyT>,
                "yautils::reflect found zero fields for a non-empty aggregate; its first field cannot be probed");
        }
        if constexpr (count <= 64)
        {
            static_assert(fieldsAreSupported<BodyT, count>(),
                          "yautils::reflect requires a supported simple aggregate without base classes, arrays, "
                          "references or bit-fields");
        }
        return count;
    }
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
    using Body = std::remove_cvref_t<BodyT>;
    if constexpr (not(std::is_class_v<Body> and std::is_aggregate_v<Body>))
    {
        static_assert(std::is_class_v<Body> and std::is_aggregate_v<Body>,
                      "yautils::reflect requires a non-union class aggregate type");
        return std::tuple<> {};
    }
    else
    {
        constexpr auto count = detail::checkedFieldsCount<Body>();
        if constexpr (count <= 64 and detail::fieldsAreSupported<Body, count>())
        {
            return detail::fieldsImpl<BodyT>(std::forward<BodyT>(body), std::integral_constant<std::size_t, count> {});
        }
        else
        {
            return std::tuple<> {};
        }
    }
}

namespace detail
{
template <class TupleT>
struct FieldsTupleOf;

template <class... FieldRefsT>
struct FieldsTupleOf<std::tuple<FieldRefsT...>>
{
    using Type = std::tuple<std::remove_cvref_t<FieldRefsT>...>;
};
}  // namespace detail

template <class BodyT>
using FieldsTuple = detail::FieldsTupleOf<decltype(fields(std::declval<BodyT&>()))>::Type;

template <std::size_t Index, class BodyT>
[[nodiscard]] constexpr decltype(auto) getField(BodyT&& body) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(std::is_class_v<Body> and std::is_aggregate_v<Body>,
                  "yautils::reflect::getField requires a non-union class aggregate type");
    static_assert(Index < fieldsCount<Body>(), "yautils::reflect::getField index is out of range");
    if constexpr (Index < fieldsCount<Body>())
    {
        return std::get<Index>(fields(std::forward<BodyT>(body)));
    }
    else
    {
        return;
    }
}

template <std::size_t Index, class BodyT>
using FieldType = std::remove_cvref_t<decltype(getField<Index>(std::declval<BodyT&>()))>;

namespace detail
{
template <class BodyT, class VisitorT, std::size_t... Indices>
constexpr void forEachFieldImpl(VisitorT& visitor, [[maybe_unused]] std::index_sequence<Indices...> indices) noexcept
{
    static_cast<void>(indices);
    (static_cast<void>(visitor(std::integral_constant<std::size_t, Indices> {})), ...);
}
}  // namespace detail

template <class BodyT, class VisitorT>
constexpr void forEachField(VisitorT visitor) noexcept
{
    using Body = std::remove_cvref_t<BodyT>;
    static_assert(std::is_class_v<Body> and std::is_aggregate_v<Body>,
                  "yautils::reflect::forEachField requires a non-union class aggregate type");
    detail::forEachFieldImpl<Body>(visitor, std::make_index_sequence<fieldsCount<Body>()> {});
}
}  // namespace yautils::reflect

#endif
