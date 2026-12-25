#include "yautils/staticHash/makeMap.hpp"

#include <array>
#include <cstddef>
#include <utility>

constexpr auto makeEntries() noexcept
{
    std::array<std::pair<unsigned, unsigned>, 1025> entries {};
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        entries[i] = {static_cast<unsigned>(i + 1), static_cast<unsigned>(i)};
    }
    return entries;
}

inline constexpr auto entries = makeEntries();
inline constexpr auto map     = yautils::staticHash::makeMap<entries>();
