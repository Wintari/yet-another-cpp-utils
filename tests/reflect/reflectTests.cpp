#include <testSupport.hpp>
#include <yautils/reflect.hpp>

#include <array>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{
using testSupport::check;
using testSupport::failureCount;

struct Empty
{
};

struct Body
{
    int         number {};
    std::string text {"unused"};
};

struct Nested
{
    int left;
    int right;
};

struct Outer
{
    Nested nested;
    int    tail;
};

template <std::size_t index>
struct Wrapper
{
    int value;
};

struct WrappedBody
{
    Wrapper<0> first;
    Wrapper<1> second;
};

struct OptionalBody
{
    int                id {};
    std::optional<int> maybe;
};

struct MoveBody
{
    std::unique_ptr<int> owned;
    int                  tag {};
};

struct ConstFields
{
    const int         number;  // NOLINT(cppcoreguidelines-avoid-const-or-ref-data-members): tests const fields
    const std::string text;    // NOLINT(cppcoreguidelines-avoid-const-or-ref-data-members): tests const fields
};

struct VolatileFields
{
    volatile int number;
    int          other;
};

struct OneField
{
    int value;
};

struct ThreeFields
{
    int first;
    int second;
    int third;
};

struct RequiredField
{
    explicit RequiredField(int input) noexcept : value(input) {}

    int value;
};

struct BodyWithRequiredField
{
    int           head;
    RequiredField tail;
};

struct RvalueOnlyVisitor
{
    void operator()([[maybe_unused]] int& number, [[maybe_unused]] std::string& text) && noexcept {}
};

struct LvalueOnlyVisitor
{
    void operator()([[maybe_unused]] int& number, [[maybe_unused]] std::string& text) & noexcept {}
};

struct MoveOnlyVisitor
{
    MoveOnlyVisitor()                                  = default;
    MoveOnlyVisitor(const MoveOnlyVisitor&)            = delete;
    MoveOnlyVisitor& operator=(const MoveOnlyVisitor&) = delete;
    MoveOnlyVisitor(MoveOnlyVisitor&&)                 = default;
    MoveOnlyVisitor& operator=(MoveOnlyVisitor&&)      = default;
    ~MoveOnlyVisitor()                                 = default;

    void operator()([[maybe_unused]] int& number, [[maybe_unused]] std::string& text) noexcept { ++state; }

    int state = 0;
};

struct StatefulIndexVisitor
{
    void operator()(auto index) noexcept
    {
        ++calls;
        sum += static_cast<int>(decltype(index)::value);
    }

    int calls = 0;
    int sum   = 0;
};

struct MoveOnlyIndexVisitor
{
    explicit MoveOnlyIndexVisitor(int& destinationInput) noexcept : destination(&destinationInput) {}

    MoveOnlyIndexVisitor(const MoveOnlyIndexVisitor&)            = delete;
    MoveOnlyIndexVisitor& operator=(const MoveOnlyIndexVisitor&) = delete;
    MoveOnlyIndexVisitor(MoveOnlyIndexVisitor&&)                 = default;
    MoveOnlyIndexVisitor& operator=(MoveOnlyIndexVisitor&&)      = default;
    ~MoveOnlyIndexVisitor()                                      = default;

    void operator()(auto index) noexcept { *destination += static_cast<int>(decltype(index)::value); }

    int* destination;
};

struct CopyCountingIndexVisitor
{
    CopyCountingIndexVisitor() = default;
    CopyCountingIndexVisitor(const CopyCountingIndexVisitor& other) noexcept : calls(other.calls) { ++copies; }
    CopyCountingIndexVisitor(CopyCountingIndexVisitor&&)                 = delete;
    CopyCountingIndexVisitor& operator=(const CopyCountingIndexVisitor&) = delete;
    CopyCountingIndexVisitor& operator=(CopyCountingIndexVisitor&&)      = delete;
    ~CopyCountingIndexVisitor()                                          = default;

    void operator()(auto index) noexcept
    {
        static_cast<void>(index);
        ++calls;
    }

    int               calls  = 0;
    static inline int copies = 0;
};

struct NonCopyableIndexVisitor
{
    NonCopyableIndexVisitor()                                          = default;
    NonCopyableIndexVisitor(const NonCopyableIndexVisitor&)            = delete;
    NonCopyableIndexVisitor& operator=(const NonCopyableIndexVisitor&) = delete;
    NonCopyableIndexVisitor(NonCopyableIndexVisitor&&)                 = delete;
    NonCopyableIndexVisitor& operator=(NonCopyableIndexVisitor&&)      = delete;
    ~NonCopyableIndexVisitor()                                         = default;

    void operator()(auto) noexcept {}
};

struct Body64
{
    int field0;
    int field1;
    int field2;
    int field3;
    int field4;
    int field5;
    int field6;
    int field7;
    int field8;
    int field9;
    int field10;
    int field11;
    int field12;
    int field13;
    int field14;
    int field15;
    int field16;
    int field17;
    int field18;
    int field19;
    int field20;
    int field21;
    int field22;
    int field23;
    int field24;
    int field25;
    int field26;
    int field27;
    int field28;
    int field29;
    int field30;
    int field31;
    int field32;
    int field33;
    int field34;
    int field35;
    int field36;
    int field37;
    int field38;
    int field39;
    int field40;
    int field41;
    int field42;
    int field43;
    int field44;
    int field45;
    int field46;
    int field47;
    int field48;
    int field49;
    int field50;
    int field51;
    int field52;
    int field53;
    int field54;
    int field55;
    int field56;
    int field57;
    int field58;
    int field59;
    int field60;
    int field61;
    int field62;
    int field63;
};

#if YAUTILS_REFLECT_TEST_LIMIT < 2
static_assert(yautils::fieldsCount<Empty>() == 0);
static_assert(yautils::fieldsCount<OneField>() == 1);
static_assert(std::same_as<yautils::FieldsTuple<OneField>, std::tuple<int>>);
static_assert(std::same_as<decltype(yautils::fields(std::declval<OneField&>())), std::tuple<int&>>);
static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<OneField&>())), int&>);
#endif

template <typename T>
concept HasFieldsCount = requires { yautils::fieldsCount<T>(); };

template <typename T>
concept HasFields = requires(T& value) { yautils::fields(value); };

template <typename T>
concept HasGetField = requires(T& value) { yautils::getField<0>(value); };

template <typename T>
concept HasForEachField = requires(T& value) { yautils::forEachField(value, [](auto&&...) {}); };

template <typename T>
concept HasForEachFieldIndex = requires { yautils::forEachFieldIndex<T>([](auto) {}); };

static_assert(not HasFieldsCount<int>);
static_assert(not HasFieldsCount<int[3]>);
static_assert(not HasFields<int>);
static_assert(not HasGetField<int>);
static_assert(not HasForEachField<int>);
static_assert(not HasForEachFieldIndex<int>);

#if YAUTILS_REFLECT_TEST_LIMIT >= 2
static_assert(yautils::fieldsCount<Empty>() == 0);
static_assert(yautils::fieldsCount<Body>() == 2);
static_assert(yautils::fieldsCount<Outer>() == 2);
static_assert(yautils::fieldsCount<WrappedBody>() == 2);
static_assert(yautils::fieldsCount<OptionalBody>() == 2);
static_assert(yautils::fieldsCount<MoveBody>() == 2);
static_assert(yautils::fieldsCount<ConstFields>() == 2);
static_assert(yautils::fieldsCount<VolatileFields>() == 2);

static_assert(std::same_as<yautils::FieldType<0, Body>, int>);
static_assert(std::same_as<yautils::FieldType<1, Body>, std::string>);
static_assert(std::same_as<yautils::FieldType<0, Outer>, Nested>);
static_assert(std::same_as<yautils::FieldType<0, WrappedBody>, Wrapper<0>>);
static_assert(std::same_as<yautils::FieldType<1, WrappedBody>, Wrapper<1>>);
static_assert(std::same_as<yautils::FieldType<0, const Body>, int>);
static_assert(std::same_as<yautils::FieldType<0, Body&>, int>);
static_assert(std::same_as<yautils::FieldType<1, OptionalBody>, std::optional<int>>);
static_assert(std::same_as<yautils::FieldType<0, ConstFields>, int>);
static_assert(std::same_as<yautils::FieldType<1, ConstFields>, std::string>);
static_assert(std::same_as<yautils::FieldType<0, VolatileFields>, int>);

static_assert(yautils::fieldsCount<OneField>() == 1);
    #if YAUTILS_REFLECT_TEST_LIMIT >= 3
static_assert(yautils::fieldsCount<ThreeFields>() == 3);
    #endif
static_assert(yautils::fieldsCount<BodyWithRequiredField>() == 2);

static_assert(std::same_as<yautils::FieldsTuple<Empty>, std::tuple<>>);
static_assert(std::same_as<yautils::FieldsTuple<Body>, std::tuple<int, std::string>>);
static_assert(std::same_as<yautils::FieldsTuple<const Body>, std::tuple<int, std::string>>);
static_assert(std::same_as<yautils::FieldsTuple<Body&>, std::tuple<int, std::string>>);
static_assert(std::same_as<yautils::FieldsTuple<BodyWithRequiredField>, std::tuple<int, RequiredField>>);
static_assert(std::same_as<std::tuple_element_t<1, yautils::FieldsTuple<Body>>, std::string>);
static_assert(std::same_as<yautils::FieldType<1, Body>, std::tuple_element_t<1, yautils::FieldsTuple<Body>>>);
static_assert(std::tuple_size_v<yautils::FieldsTuple<Body>> == yautils::fieldsCount<Body>());

static_assert(std::same_as<decltype(yautils::fields(std::declval<Empty&>())), std::tuple<>>);
static_assert(std::same_as<decltype(yautils::fields(std::declval<Body&>())), std::tuple<int&, std::string&>>);
static_assert(
    std::same_as<decltype(yautils::fields(std::declval<const Body&>())), std::tuple<const int&, const std::string&>>);
static_assert(std::same_as<decltype(yautils::fields(std::declval<Body&&>())), std::tuple<int&&, std::string&&>>);
static_assert(std::same_as<decltype(yautils::fields(std::declval<const Body&&>())),
                           std::tuple<const int&&, const std::string&&>>);

static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<Body&>())), int&>);
static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<const Body&>())), const int&>);
static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<Body&&>())), int&&>);
static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<const Body&&>())), const int&&>);
static_assert(std::same_as<decltype(yautils::getField<1>(std::declval<Body&>())), std::string&>);
static_assert(std::same_as<decltype(yautils::getField<1>(std::declval<const Body&&>())), const std::string&&>);
static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<MoveBody&>())), std::unique_ptr<int>&>);
static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<MoveBody&&>())), std::unique_ptr<int>&&>);
static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<ConstFields&>())), const int&>);
static_assert(std::same_as<decltype(yautils::getField<1>(std::declval<ConstFields&>())), const std::string&>);
static_assert(std::same_as<decltype(yautils::getField<0>(std::declval<VolatileFields&>())), volatile int&>);

static_assert(noexcept(yautils::fieldsCount<Body>()));
static_assert(noexcept(yautils::fields(std::declval<Body&>())));
static_assert(noexcept(yautils::fields(std::declval<const Body&>())));
static_assert(noexcept(yautils::fields(std::declval<Body&&>())));
static_assert(noexcept(yautils::getField<0>(std::declval<Body&>())));
static_assert(noexcept(yautils::forEachField(std::declval<Body&>(), [](auto&&...) noexcept {})));
static_assert(std::same_as<decltype(yautils::forEachField(std::declval<Body&>(), [](auto&&...) noexcept {})), void>);
static_assert(
    std::same_as<decltype(yautils::forEachField(std::declval<Body&>(), [](auto&&...) noexcept { return 7; })), int>);

static_assert(std::same_as<decltype(yautils::forEachField(std::declval<const Body&>(),
                                                          [](const int&, const std::string&) noexcept {})),
                           void>);
static_assert(std::same_as<decltype(yautils::forEachField(std::declval<Body&&>(), [](auto&&...) noexcept {})), void>);

constexpr bool forEachFieldRvalueCategories = []
{
    Outer outer {};
    bool  okay = false;
    yautils::forEachField(static_cast<Outer&&>(outer),
                          [&](auto&& nested, auto&& tail)
                          { okay = std::same_as<decltype(nested), Nested&&> and std::same_as<decltype(tail), int&&>; });
    return okay;
}();
static_assert(forEachFieldRvalueCategories);

static_assert(std::same_as<decltype(yautils::forEachField(std::declval<const Body&&>(),
                                                          [](const int&&, const std::string&&) noexcept {})),
                           void>);
static_assert(std::same_as<decltype(yautils::forEachField(std::declval<volatile Body&>(),
                                                          [](volatile int&, volatile std::string&) noexcept {})),
                           void>);

static_assert(requires { yautils::forEachField(std::declval<Body&>(), RvalueOnlyVisitor {}); });
static_assert(not std::is_invocable_v<RvalueOnlyVisitor&, int&, std::string&>);
static_assert(requires { yautils::forEachField(std::declval<Body&>(), std::declval<LvalueOnlyVisitor&>()); });
static_assert(requires { yautils::forEachField(std::declval<Body&>(), MoveOnlyVisitor {}); });

constexpr bool forEachFieldVisitsFields = []
{
    Outer outer {
        .nested = {.left = 1, .right = 2},
        .tail   = 3,
    };
    int sum = 0;
    yautils::forEachField(outer,
                          [&](Nested& nested, int& tail)
                          {
                              sum          = nested.left + nested.right + tail;
                              nested.left += 10;
                              tail        += 20;
                          });
    return sum == 6 and outer.nested.left == 11 and outer.tail == 23;
}();
static_assert(forEachFieldVisitsFields);

constexpr bool emptyVisited = []
{
    Empty empty {};
    bool  called = false;
    yautils::forEachField(empty,
                          [&](auto&&... fields)
                          {
                              static_assert(sizeof...(fields) == 0);
                              called = true;
                          });
    return called;
}();
static_assert(emptyVisited);

static_assert(noexcept(yautils::forEachFieldIndex<Body>([](auto) noexcept {})));
static_assert(std::same_as<decltype(yautils::forEachFieldIndex<Body>([](auto) noexcept {})), void>);
static_assert(std::same_as<decltype(yautils::forEachFieldIndex<Body>([](auto) { return 7; })), void>);
static_assert(requires(NonCopyableIndexVisitor& visitor) { yautils::forEachFieldIndex<Body>(visitor); });

constexpr auto bodyIndices = []
{
    std::array<std::size_t, yautils::fieldsCount<Body>()> result {};
    std::size_t                                           next = 0;
    yautils::forEachFieldIndex<Body>(
        [&](auto index)
        {
            constexpr auto current = decltype(index)::value;
            static_assert(std::same_as<decltype(index), std::integral_constant<std::size_t, current>>);
            result.at(next++) = current;
        });
    return result;
}();
static_assert(bodyIndices == std::array<std::size_t, 2> {0, 1});

constexpr bool emptyIndexVisited = []
{
    bool called = false;
    yautils::forEachFieldIndex<Empty>([&](auto) { called = true; });
    return called;
}();
static_assert(not emptyIndexVisited);

template <std::size_t limit, class BodyT>
constexpr bool body64Coverage()
{
    if constexpr (limit >= 64)
    {
        static_assert(yautils::fieldsCount<BodyT>() == 64);
        static_assert(std::same_as<yautils::FieldType<63, BodyT>, int>);
        static_assert(std::tuple_size_v<yautils::FieldsTuple<BodyT>> == 64);
        static_assert(std::same_as<std::tuple_element_t<63, yautils::FieldsTuple<BodyT>>, int>);

        BodyT body {};
        yautils::getField<63>(body) = 63;
        bool        okay            = body.field63 == 63;
        std::size_t expected        = 0;
        yautils::forEachField(body,
                              [&](auto&... fields)
                              {
                                  auto assign = [&](auto& field)
                                  {
                                      okay  = okay and std::same_as<decltype(field), int&>;
                                      field = static_cast<int>(expected++);
                                  };
                                  (assign(fields), ...);
                              });
        std::size_t readIndex = 0;
        yautils::forEachField(body,
                              [&](auto&... fields)
                              {
                                  auto checkField = [&](const auto& field)
                                  {
                                      okay = okay and field == static_cast<int>(readIndex++);
                                  };
                                  (checkField(fields), ...);
                              });
        return okay and expected == 64 and readIndex == 64;
    }
    else
    {
        return true;
    }
}
static_assert(body64Coverage<yautils::maxFields, Body64>());
#endif

#if YAUTILS_REFLECT_TEST_LIMIT >= 2
void testAccess()
{
    Body body {.number = 41, .text = "hello"};
    yautils::getField<0>(body) = 42;
    yautils::getField<1>(body).push_back('!');
    check(body.number == 42, "getField<0> mutates the first field");
    check(body.text == "hello!", "getField<1> mutates the second field");

    const Body& constBody = body;
    check(yautils::getField<0>(constBody) == 42, "getField reads a const field");
    check(yautils::getField<1>(constBody) == "hello!", "getField reads a const string field");

    std::string moved = yautils::getField<1>(std::move(body));
    check(moved == "hello!", "getField forwards an rvalue field");
}

void testFieldsView()
{
    Body body {.number = 1, .text = "a"};
    auto refs         = yautils::fields(body);
    std::get<0>(refs) = 10;
    std::get<1>(refs).push_back('!');
    check(body.number == 10, "fields returns mutable references");
    check(body.text == "a!", "fields exposes string field mutation");

    const Body& constBody = body;
    auto        constRefs = yautils::fields(constBody);
    check(std::get<0>(constRefs) == 10, "fields keeps constness");
    check(std::get<1>(constRefs) == "a!", "fields exposes a const string field");

    auto        moved = yautils::fields(std::move(body));
    std::string text  = std::get<1>(std::move(moved));
    check(text == "a!", "fields preserves rvalue field category");
}

void testConstFields()
{
    ConstFields body {.number = 42, .text = "const"};
    check(yautils::getField<0>(body) == 42, "getField reads a const int field");
    check(yautils::getField<1>(body) == "const", "getField reads a const string field");
}

void testOptionalField()
{
    OptionalBody body {.id = 1, .maybe = 5};
    auto&        maybe = yautils::getField<1>(body);
    check(maybe.has_value() and *maybe == 5, "getField accesses a std::optional field");
}

void testMoveOnly()
{
    MoveBody body {.owned = std::make_unique<int>(5), .tag = 7};
    auto     owned = yautils::getField<0>(std::move(body));
    check(owned != nullptr and *owned == 5, "getField moves a move-only field");
    check(yautils::getField<1>(body) == 7, "getField leaves an unrelated field intact");
}

void testForEach()
{
    Body        body {.number = 1, .text = "a"};
    std::size_t calls  = 0;
    int         result = yautils::forEachField(body,
                                               [&](int& number, std::string& text)
                                               {
                                           ++calls;
                                           number += 10;
                                           text.push_back('!');
                                           return 5;
                                               });
    check(calls == 1, "forEachField invokes the visitor once with all fields");
    check(result == 5, "forEachField returns the visitor result");
    check(body.number == 11, "forEachField receives mutable field references");
    check(body.text == "a!", "forEachField can mutate string fields");
}

void testForEachFieldIndexVisitor()
{
    StatefulIndexVisitor stateful;
    yautils::forEachFieldIndex<Body>(stateful);
    check(stateful.calls == 2, "forEachFieldIndex invokes a stateful lvalue visitor for each field");
    check(stateful.sum == 1, "forEachFieldIndex shares one stateful lvalue visitor across invocations");

    int                  sum = 0;
    MoveOnlyIndexVisitor moveOnly {sum};
    yautils::forEachFieldIndex<Body>(std::move(moveOnly));
    check(sum == 1, "forEachFieldIndex invokes a move-only rvalue visitor");

    CopyCountingIndexVisitor::copies = 0;
    CopyCountingIndexVisitor notCopied;
    yautils::forEachFieldIndex<Body>(notCopied);
    check(notCopied.calls == 2, "forEachFieldIndex invokes an lvalue visitor for each field");
    check(CopyCountingIndexVisitor::copies == 0, "forEachFieldIndex does not copy an lvalue visitor");
}
#endif
}  // namespace

int main()
{
#if YAUTILS_REFLECT_TEST_LIMIT >= 2
    testAccess();
    testFieldsView();
    testConstFields();
    testOptionalField();
    testMoveOnly();
    testForEach();
    testForEachFieldIndexVisitor();
#else
    OneField field {42};
    check(yautils::fieldsCount<OneField>() == 1, "single-field aggregate has one field");
    check(yautils::getField<0>(field) == 42, "single-field access works at limit 1");
#endif
    if (failureCount() != 0)
    {
        std::cerr << failureCount() << " check(s) failed\n";
    }
    return failureCount() == 0 ? 0 : 1;
}
