#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <utility>

inline constexpr std::array entries {
    std::pair {0U, 10U},
    std::pair {2U, 20U},
    std::pair {0U, 30U}
};
inline constexpr auto map = yautils::staticHash::makeMap<entries>();
