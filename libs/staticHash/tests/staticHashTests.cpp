#include "yautils/staticHash.hpp"

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <type_traits>
#include <utility>

namespace staticHash = yautils::staticHash;

namespace
{
int& failures()
{
    static int count = 0;
    return count;
}

void check(bool condition, const char* what)
{
    if (not condition)
    {
        std::cerr << "FAIL: " << what << "\n";
        ++failures();
    }
}

constexpr std::uint64_t mix(std::uint64_t value) noexcept
{
    value += 0x9e3779b97f4a7c15ULL;
    value  = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value  = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

template <std::size_t Size>
constexpr auto makeRandomEntries(std::uint64_t offset) noexcept
{
    std::array<std::pair<std::uint64_t, std::uint64_t>, Size> entries {};
    std::size_t                                               index = 0;
    for (auto& entry : entries)
    {
        auto key = mix((2U * index) + 1U + offset);
        if (key == 0)
        {
            key = 1;
        }
        entry = {key, (key * 3U) + 1U};
        ++index;
    }
    return entries;
}

template <class EntriesT, class MapT>
constexpr bool containsEveryEntry(const EntriesT& entries, const MapT& map) noexcept
{
    return std::ranges::all_of(entries,
                               [&map](const auto& entry)
                               {
                                   const auto* value = map.find(entry.first);
                                   return value != nullptr and *value == entry.second;
                               });
}

template <class EntriesT>
constexpr std::uint64_t firstAbsentKey(const EntriesT& entries) noexcept
{
    for (std::uint64_t candidate = 1;; ++candidate)
    {
        const bool found =
            std::ranges::any_of(entries, [candidate](const auto& entry) { return entry.first == candidate; });
        if (not found)
        {
            return candidate;
        }
    }
}

struct Payload
{
    int  first {};
    long second {};
};

consteval auto makeLongChainEntries() noexcept
{
    std::array<std::pair<std::uint64_t, std::uint64_t>, 65> entries {};
    auto*                                                   next = entries.begin();
    for (std::uint64_t candidate = 1; next != entries.end(); ++candidate)
    {
        const auto homeSlot = (candidate * staticHash::detail::swissMix) >> 55U;
        if (homeSlot == 0)
        {
            *next = {candidate, (candidate * 2U) + 1U};
            ++next;
        }
    }
    return entries;
}

consteval auto makeZeroSwissEntries() noexcept
{
    std::array<std::pair<std::uint64_t, std::uint64_t>, 65> entries {};
    std::uint64_t                                           key = 0;
    for (auto& entry : entries)
    {
        entry = {key, (key * 3U) + 1U};
        ++key;
    }
    return entries;
}

inline constexpr std::array<std::pair<std::uint32_t, std::uint32_t>, 0> emptyEntries {};
inline constexpr auto                                                   emptyMap = staticHash::makeMap<emptyEntries>();
static_assert(emptyMap.find(1U) == nullptr);
static_assert(emptyMap.find(0U) == nullptr);

inline constexpr std::array emptySlotZeroEntries {
    std::pair {2U, 20U},
    std::pair {3U, 30U},
    std::pair {4U, 40U},
};
inline constexpr auto emptySlotZeroMap = staticHash::makeMap<emptySlotZeroEntries>();
static_assert(staticHash::detail::buildPlan<emptySlotZeroEntries>().kind == staticHash::detail::PlanKind::Perfect);
static_assert(staticHash::detail::buildPlan<emptySlotZeroEntries>().slots == 4U);
static_assert(emptySlotZeroMap.find(0U) == nullptr);
static_assert(emptySlotZeroMap.find(4U) != nullptr and *emptySlotZeroMap.find(4U) == 40U);

inline constexpr std::array singleEntries {
    std::pair {7U, 70U},
};
inline constexpr auto singleMap = staticHash::makeMap<singleEntries>();
static_assert(singleMap.find(7U) != nullptr and *singleMap.find(7U) == 70U);
static_assert(singleMap.find(8U) == nullptr);
static_assert(singleMap.find(0U) == nullptr);

inline constexpr std::array zeroSingletonEntries {
    std::pair {0U, 100U},
};
inline constexpr auto zeroSingletonMap = staticHash::makeMap<zeroSingletonEntries>();
static_assert(zeroSingletonMap.find(0U) != nullptr and *zeroSingletonMap.find(0U) == 100U);
static_assert(zeroSingletonMap.find(1U) == nullptr);

inline constexpr std::array smallEntries {
    std::pair {3U, 30U},
    std::pair {1U, 10U},
    std::pair {2U, 20U},
};
inline constexpr auto smallMap = staticHash::makeMap<smallEntries>();
static_assert(containsEveryEntry(smallEntries, smallMap));
static_assert(smallMap.find(4U) == nullptr);

inline constexpr std::array zeroPhfEntries {
    std::pair {0U, 100U},
    std::pair {1U, 11U },
    std::pair {2U, 22U },
};
inline constexpr auto zeroPhfMap = staticHash::makeMap<zeroPhfEntries>();
static_assert(staticHash::detail::buildPlan<zeroPhfEntries>().kind == staticHash::detail::PlanKind::Perfect);
static_assert(staticHash::detail::buildPlan<zeroPhfEntries>().slots == 4U);
static_assert(zeroPhfMap.find(0U) != nullptr and *zeroPhfMap.find(0U) == 100U);
static_assert(zeroPhfMap.find(3U) == nullptr);

inline constexpr std::array<std::pair<std::uint8_t, unsigned>, 3> uint8Entries {
    {
     {1, 10},
     {2, 20},
     {255, 30},
     },
};
inline constexpr auto uint8Map = staticHash::makeMap<uint8Entries>();
static_assert(containsEveryEntry(uint8Entries, uint8Map));
static_assert(uint8Map.find(3) == nullptr);

inline constexpr std::array<std::pair<std::uint16_t, unsigned>, 2> uint16Entries {
    {
     {1, 11},
     {50000, 22},
     },
};
inline constexpr auto uint16Map = staticHash::makeMap<uint16Entries>();
static_assert(containsEveryEntry(uint16Entries, uint16Map));

inline constexpr std::array<std::pair<std::uint64_t, Payload>, 2> payloadEntries {
    {
     {1, Payload {.first = 2, .second = 3}},
     {9, Payload {.first = 4, .second = 5}},
     },
};
inline constexpr auto payloadMap = staticHash::makeMap<payloadEntries>();
static_assert(payloadMap.find(1) != nullptr and payloadMap.find(1)->second == 3);
static_assert(payloadMap.find(9) != nullptr and payloadMap.find(9)->first == 4);
static_assert(payloadMap.find(2) == nullptr);

static_assert(staticHash::maxKeys == 1024);

inline constexpr auto nextTierEntries = makeRandomEntries<8>(2);
inline constexpr auto nextTierMap     = staticHash::makeMap<nextTierEntries>();
static_assert(containsEveryEntry(nextTierEntries, nextTierMap));
static_assert(nextTierMap.find(firstAbsentKey(nextTierEntries)) == nullptr);
static_assert(staticHash::detail::buildPlan<nextTierEntries>().kind == staticHash::detail::PlanKind::Perfect);
static_assert(staticHash::detail::buildPlan<nextTierEntries>().slots == 16U);

inline constexpr auto phfEntries = makeRandomEntries<64>(0);
inline constexpr auto phfMap     = staticHash::makeMap<phfEntries>();
static_assert(containsEveryEntry(phfEntries, phfMap));
static_assert(noexcept(staticHash::makeMap<phfEntries>()));
static_assert(phfMap.find(firstAbsentKey(phfEntries)) == nullptr);
static_assert(noexcept(phfMap.find(0U)));
static_assert(phfMap.find(0U) == nullptr);
static_assert(staticHash::detail::buildPlan<phfEntries>().kind == staticHash::detail::PlanKind::Perfect);

inline constexpr auto fallbackEntries = makeRandomEntries<64>(1000);
inline constexpr auto fallbackMap     = staticHash::makeMap<fallbackEntries>();
static_assert(containsEveryEntry(fallbackEntries, fallbackMap));
static_assert(fallbackMap.find(firstAbsentKey(fallbackEntries)) == nullptr);
static_assert(staticHash::detail::buildPlan<fallbackEntries>().kind == staticHash::detail::PlanKind::Swiss);

inline constexpr auto entries65 = makeRandomEntries<65>(0);
inline constexpr auto map65     = staticHash::makeMap<entries65>();
static_assert(std::is_same_v<std::remove_cvref_t<decltype(map65)>,
                             staticHash::detail::PointerSwissMap<std::uint64_t, std::uint64_t, 65, 512>>);
static_assert(containsEveryEntry(entries65, map65));
static_assert(map65.find(firstAbsentKey(entries65)) == nullptr);
static_assert(map65.find(0U) == nullptr);

inline constexpr auto zeroSwissEntries = makeZeroSwissEntries();
inline constexpr auto zeroSwissMap     = staticHash::makeMap<zeroSwissEntries>();
static_assert(zeroSwissMap.find(0U) != nullptr and *zeroSwissMap.find(0U) == 1U);
static_assert(zeroSwissMap.find(65U) == nullptr);

inline constexpr auto entries1024 = makeRandomEntries<1024>(0);
inline constexpr auto map1024     = staticHash::makeMap<entries1024>();
static_assert(std::is_same_v<std::remove_cvref_t<decltype(map1024)>,
                             staticHash::detail::PointerSwissMap<std::uint64_t, std::uint64_t, 1024, 4096>>);
static_assert(containsEveryEntry(entries1024, map1024));
static_assert(map1024.find(firstAbsentKey(entries1024)) == nullptr);
inline constexpr auto longChainEntries = makeLongChainEntries();
inline constexpr auto longChainMap     = staticHash::makeMap<longChainEntries>();
static_assert(longChainEntries.front().first == 233U and longChainEntries.back().first == 32838U);
static_assert(containsEveryEntry(longChainEntries, longChainMap));
static_assert(longChainMap.find(firstAbsentKey(longChainEntries)) == nullptr);
static_assert(longChainMap.find(33448U) == nullptr);  // same Swiss home slot as the 65-key chain, but not present

static_assert(not std::is_copy_constructible_v<decltype(emptyMap)> and
              not std::is_move_constructible_v<decltype(emptyMap)>);
static_assert(not std::is_copy_constructible_v<decltype(singleMap)> and
              not std::is_move_constructible_v<decltype(singleMap)>);
static_assert(not std::is_copy_constructible_v<decltype(smallMap)> and
              not std::is_move_constructible_v<decltype(smallMap)>);
static_assert(not std::is_copy_constructible_v<decltype(fallbackMap)> and
              not std::is_move_constructible_v<decltype(fallbackMap)>);
static_assert(not std::is_copy_constructible_v<decltype(map65)> and not std::is_move_constructible_v<decltype(map65)>);
static_assert(not std::is_copy_assignable_v<decltype(map65)> and not std::is_move_assignable_v<decltype(map65)>);

void testRuntime()
{
    check(smallMap.find(2U) != nullptr and *smallMap.find(2U) == 20U, "find returns a pointer to a stored value");
    check(smallMap.find(5U) == nullptr, "find returns nullptr for an absent key");
    check(emptySlotZeroMap.find(0U) == nullptr, "find(0) is a miss even when the PHF table has an empty zero slot");
    check(zeroSingletonMap.find(0U) != nullptr and *zeroSingletonMap.find(0U) == 100U,
          "the singleton table supports key 0");
    check(zeroPhfMap.find(0U) != nullptr and *zeroPhfMap.find(0U) == 100U, "the PHF table supports key 0");
    check(zeroSwissMap.find(0U) != nullptr and *zeroSwissMap.find(0U) == 1U, "the Swiss table supports key 0");
    check(phfMap.find(phfEntries.front().first) != nullptr, "the PHF path returns a stored value");
    check(nextTierMap.find(nextTierEntries.front().first) != nullptr, "PHF succeeds after an exhausted capacity tier");
    check(phfMap.find(firstAbsentKey(phfEntries)) == nullptr, "the PHF path rejects an absent key");
    check(fallbackMap.find(fallbackEntries.front().first) != nullptr, "the Swiss path returns a stored value");
    check(map1024.find(entries1024.back().first) != nullptr, "the 1024-key Swiss table returns a stored value");
    check(map1024.find(firstAbsentKey(entries1024)) == nullptr, "the 1024-key Swiss table rejects an absent key");
    check(payloadMap.find(9) != nullptr and payloadMap.find(9)->second == 5, "custom value types are returned intact");
    check(longChainMap.find(longChainEntries.back().first) != nullptr,
          "the long-chain Swiss table returns a stored value");
}
}  // namespace

int main()
{
    testRuntime();
    if (failures() != 0)
    {
        return 1;
    }
    std::cout << "staticHash tests passed\n";
}
