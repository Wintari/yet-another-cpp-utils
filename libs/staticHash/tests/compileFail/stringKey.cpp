#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <utility>

using StringKey = std::array<char, 4>;

inline constexpr std::array<std::pair<StringKey, unsigned>, 1> entries {{{StringKey {'a', 'b', 'c', '\0'}, 1u}}};
inline constexpr auto                                          map = yautils::staticHash::makeMap<entries>();
