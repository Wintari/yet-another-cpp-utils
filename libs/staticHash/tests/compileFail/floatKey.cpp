#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <utility>

inline constexpr std::array entries {
    std::pair {1.5f, 10u},
    std::pair {2.5f, 20u}
};
inline constexpr auto map = yautils::staticHash::makeMap<entries>();
