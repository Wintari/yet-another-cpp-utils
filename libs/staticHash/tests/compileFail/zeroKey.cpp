#include "yautils/staticHash.hpp"

#include <array>
#include <utility>

inline constexpr std::array entries {std::pair {0u, 10u}, std::pair {2u, 20u}};
inline constexpr auto map = yautils::staticHash::makeMap<entries>();
