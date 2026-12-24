#include "yautils/staticHash.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

static_assert(yautils::staticHash::maxKeys == 64);

constexpr auto makeEntries() noexcept
{
    std::array<std::pair<std::uint32_t, std::uint32_t>, 64> entries {};
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        entries[i] = {static_cast<std::uint32_t>(i + 1), static_cast<std::uint32_t>(i)};
    }
    return entries;
}

inline constexpr auto entries = makeEntries();
inline constexpr auto table   = yautils::staticHash::makeMap<entries>();
static_assert(table.find(64U) != nullptr);
static_assert(table.find(65U) == nullptr);
