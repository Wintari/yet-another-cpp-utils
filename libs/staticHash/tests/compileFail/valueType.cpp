#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <utility>

struct NoDefault
{
    constexpr explicit NoDefault(int input) noexcept : value(input) {}

    int value;
};

inline constexpr std::array<std::pair<unsigned, NoDefault>, 1> entries {{{1u, NoDefault {5}}}};
inline constexpr auto                                          map = yautils::staticHash::makeMap<entries>();
