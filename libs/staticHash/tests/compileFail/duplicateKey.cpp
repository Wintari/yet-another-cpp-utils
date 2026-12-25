#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <utility>

inline constexpr std::array entries {
    std::pair {1u, 10u},
    std::pair {2u, 20u},
    std::pair {1u, 30u}
};
inline constexpr auto map = yautils::staticHash::makeMap<entries>();
