#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <utility>

inline constexpr std::array<std::pair<const unsigned, unsigned>, 2> entries {
    {{1U, 10U}, {2U, 20U}}
};
inline constexpr auto map = yautils::staticHash::makeMap<entries>();
