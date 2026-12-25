#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <utility>

inline constexpr std::array<std::pair<bool, unsigned>, 2> entries {
    {{false, 1u}, {true, 2u}}
};
inline constexpr auto map = yautils::staticHash::makeMap<entries>();
