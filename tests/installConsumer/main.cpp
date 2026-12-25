#include "yautils/expected.hpp"
#include "yautils/reflect.hpp"
#include "yautils/staticHash/makeMap.hpp"
#include "yautils/staticHash/maxKeys.hpp"

#include <array>
#include <utility>

struct Payload
{
    int  first {};
    long second {};
};

inline constexpr std::array entries {
    std::pair {1U, 10},
    std::pair {2U, 20},
};
inline constexpr auto table = yautils::staticHash::makeMap<entries>();

static_assert(table.find(1U) != nullptr and *table.find(1U) == 10);
static_assert(yautils::fieldsCount<Payload>() == 2);

int main()
{
    yautils::Expected<int, int> expected(40);
    auto                        mapped = expected.map([](int value) { return value + 2; });
    Payload                     payload {.first = 1, .second = 2};
    yautils::getField<0>(payload) = 42;
    return mapped.hasValue() and mapped.value() == 42 and payload.first == 42 ? 0 : 1;
}
