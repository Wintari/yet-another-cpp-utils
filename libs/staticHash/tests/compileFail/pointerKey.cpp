#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <utility>

inline constexpr unsigned                                            pointed = 1;
inline constexpr std::array<std::pair<const unsigned*, unsigned>, 1> entries {{{&pointed, 1u}}};
inline constexpr auto                                                map = yautils::staticHash::makeMap<entries>();
