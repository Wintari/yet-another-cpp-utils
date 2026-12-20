#include "yautils/reflect.hpp"

#include <array>
#include <concepts>
#include <cstddef>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>

namespace reflect = yautils::reflect;

namespace
{
int& failures()
{
    static int count = 0;
    return count;
}

void check(bool condition, const char* what)
{
    if (not condition)
    {
        std::cerr << "FAIL: " << what << "\n";
        ++failures();
    }
}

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

template <std::size_t Index>
struct Wrapper
{
    int value;
};

struct WrappedBody
{
    Wrapper<0> first;
    Wrapper<1> second;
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

static_assert(reflect::fieldCount<Empty>() == 0);
static_assert(reflect::fieldCount<Body>() == 2);
static_assert(reflect::fieldCount<Outer>() == 2);
static_assert(reflect::fieldCount<WrappedBody>() == 2);
static_assert(reflect::fieldCount<Body64>() == 64);

static_assert(std::same_as<reflect::FieldType<0, Body>, int>);
static_assert(std::same_as<reflect::FieldType<1, Body>, std::string>);
static_assert(std::same_as<reflect::FieldType<0, Outer>, Nested>);
static_assert(std::same_as<reflect::FieldType<0, WrappedBody>, Wrapper<0>>);
static_assert(std::same_as<reflect::FieldType<1, WrappedBody>, Wrapper<1>>);
static_assert(std::same_as<reflect::FieldType<63, Body64>, int>);

static_assert(std::same_as<decltype(reflect::get<0>(std::declval<Body&>())), int&>);
static_assert(std::same_as<decltype(reflect::get<0>(std::declval<const Body&>())), const int&>);
static_assert(std::same_as<decltype(reflect::get<0>(std::declval<Body&&>())), int&&>);
static_assert(std::same_as<decltype(reflect::get<0>(std::declval<const Body&&>())), const int&&>);
static_assert(std::same_as<decltype(reflect::get<1>(std::declval<Body&>())), std::string&>);

static_assert(noexcept(reflect::fieldCount<Body>()));
static_assert(noexcept(reflect::get<0>(std::declval<Body&>())));
static_assert(noexcept(reflect::forEachField<Body>([](auto) noexcept {})));

constexpr auto bodyIndices = []
{
    std::array<std::size_t, reflect::fieldCount<Body>()> result {};
    std::size_t                                          next = 0;
    reflect::forEachField<Body>(
        [&](auto index)
        {
            constexpr auto current = decltype(index)::value;
            static_assert(std::same_as<decltype(index), std::integral_constant<std::size_t, current>>);
            result.at(next++) = current;
        });
    return result;
}();
static_assert(bodyIndices == std::array<std::size_t, 2> {0, 1});

constexpr bool emptyVisited = []
{
    bool called = false;
    reflect::forEachField<Empty>([&](auto) { called = true; });
    return called;
}();
static_assert(not emptyVisited);

constexpr int lastField64 = []
{
    Body64 body {};
    reflect::get<63>(body) = 63;
    return body.field63;
}();
static_assert(lastField64 == 63);

constexpr std::size_t lastIndex64 = []
{
    std::size_t last = 0;
    reflect::forEachField<Body64>([&](auto index) { last = decltype(index)::value; });
    return last;
}();
static_assert(lastIndex64 == 63);

void testAccess()
{
    Body body {.number = 41, .text = "hello"};
    reflect::get<0>(body) = 42;
    reflect::get<1>(body).push_back('!');
    check(body.number == 42, "get<0> mutates the first field");
    check(body.text == "hello!", "get<1> mutates the second field");

    const Body& constBody = body;
    check(reflect::get<0>(constBody) == 42, "get reads a const field");
    check(reflect::get<1>(constBody) == "hello!", "get reads a const string field");

    std::string moved = reflect::get<1>(std::move(body));
    check(moved == "hello!", "get forwards an rvalue field");
}

void testForEach()
{
    Body        body {.number = 1, .text = "a"};
    std::size_t visited = 0;
    reflect::forEachField<Body>(
        [&](auto index)
        {
            ++visited;
            if constexpr (decltype(index)::value == 0)
            {
                reflect::get<0>(body) += 10;
            }
            else
            {
                reflect::get<1>(body).push_back('!');
            }
        });
    check(visited == 2, "forEachField visits every field once");
    check(body.number == 11, "forEachField can mutate through get");
    check(body.text == "a!", "forEachField can mutate string fields");
}
}  // namespace

int main()
{
    testAccess();
    testForEach();
    if (failures() != 0)
    {
        std::cerr << failures() << " check(s) failed\n";
    }
    return failures() == 0 ? 0 : 1;
}
