#include <testSupport.hpp>
#include <yautils/staticHash/map.hpp>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <type_traits>
#include <utility>

namespace
{
using testSupport::check;
using testSupport::failureCount;

constexpr std::uint64_t mix(std::uint64_t value) noexcept
{
    value += 0x9e3779b97f4a7c15ULL;
    value  = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value  = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

template <std::size_t entriesCount>
constexpr auto makeRandomEntries(std::uint64_t offset) noexcept
{
    std::array<std::pair<std::uint64_t, std::uint64_t>, entriesCount> entries {};
    std::size_t                                                       index = 0;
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

struct NoDefaultValue
{
    int value;

    constexpr explicit NoDefaultValue(int input) noexcept : value(input) {}
    NoDefaultValue() = delete;
};

consteval auto makeLongChainEntries() noexcept
{
    constexpr std::uint64_t                                 maxCandidate = 1'000'000;
    std::array<std::pair<std::uint64_t, std::uint64_t>, 65> entries {};
    auto*                                                   next = entries.begin();
    for (std::uint64_t candidate = 1; next != entries.end() and candidate < maxCandidate; ++candidate)
    {
        const auto homeSlot = (candidate * yautils::staticHash::details::defaultMultiplier) >> 55U;
        if (homeSlot == 0)
        {
            *next = {candidate, (candidate * 2U) + 1U};
            ++next;
        }
    }
    return entries;
}

consteval auto makeZeroFallbackEntries() noexcept
{
    auto entries    = makeRandomEntries<64>(1000);
    entries.front() = {0U, 1U};
    return entries;
}

template <std::size_t entriesCount>
constexpr auto makeSequentialEntries() noexcept
{
    std::array<std::pair<std::uint64_t, std::uint64_t>, entriesCount> entries {};
    std::uint64_t                                                     value = 0;
    for (auto& entry : entries)
    {
        entry = {value + 1U, value * 10U};
        ++value;
    }
    return entries;
}

inline constexpr std::array<std::pair<std::uint32_t, std::uint32_t>, 0> emptyEntries {};
inline constexpr auto emptyMap = yautils::staticHash::makeMap<emptyEntries>();
static_assert(emptyMap.find(1U) == nullptr);
static_assert(emptyMap.find(0U) == nullptr);

inline constexpr std::array emptySlotZeroEntries {
    std::pair {2U, 20U},
    std::pair {3U, 30U},
    std::pair {4U, 40U},
};
inline constexpr auto emptySlotZeroMap = yautils::staticHash::makeMap<emptySlotZeroEntries>();
static_assert(yautils::staticHash::details::buildPlan<emptySlotZeroEntries>().maxProbe == 1);
static_assert(emptySlotZeroMap.find(0U) == nullptr);
static_assert(emptySlotZeroMap.find(4U) != nullptr and *emptySlotZeroMap.find(4U) == 40U);

inline constexpr std::array singleEntries {
    std::pair {7U, 70U},
};
inline constexpr auto singleMap = yautils::staticHash::makeMap<singleEntries>();
static_assert(singleMap.find(7U) != nullptr and *singleMap.find(7U) == 70U);
static_assert(singleMap.find(8U) == nullptr);
static_assert(singleMap.find(0U) == nullptr);

inline constexpr std::array zeroSingletonEntries {
    std::pair {0U, 100U},
};
inline constexpr auto zeroSingletonMap = yautils::staticHash::makeMap<zeroSingletonEntries>();
static_assert(zeroSingletonMap.find(0U) != nullptr and *zeroSingletonMap.find(0U) == 100U);
static_assert(zeroSingletonMap.find(1U) == nullptr);

inline constexpr std::array smallEntries {
    std::pair {3U, 30U},
    std::pair {1U, 10U},
    std::pair {2U, 20U},
};
inline constexpr auto smallMap = yautils::staticHash::makeMap<smallEntries>();
static_assert(containsEveryEntry(smallEntries, smallMap));
static_assert(smallMap.find(4U) == nullptr);

inline constexpr std::array zeroPhfEntries {
    std::pair {0U, 100U},
    std::pair {1U, 11U },
    std::pair {2U, 22U },
};
inline constexpr auto zeroPhfMap = yautils::staticHash::makeMap<zeroPhfEntries>();
static_assert(yautils::staticHash::details::buildPlan<zeroPhfEntries>().maxProbe == 1);
static_assert(zeroPhfMap.find(0U) != nullptr and *zeroPhfMap.find(0U) == 100U);
static_assert(zeroPhfMap.find(3U) == nullptr);

inline constexpr std::array<std::pair<std::uint8_t, unsigned>, 3> uint8Entries {
    {
     {1, 10},
     {2, 20},
     {255, 30},
     },
};
inline constexpr auto uint8Map = yautils::staticHash::makeMap<uint8Entries>();
static_assert(containsEveryEntry(uint8Entries, uint8Map));
static_assert(uint8Map.find(3) == nullptr);

inline constexpr std::array<std::pair<std::uint16_t, unsigned>, 2> uint16Entries {
    {
     {1, 11},
     {50000, 22},
     },
};
inline constexpr auto uint16Map = yautils::staticHash::makeMap<uint16Entries>();
static_assert(containsEveryEntry(uint16Entries, uint16Map));

inline constexpr std::array<std::pair<std::uint64_t, Payload>, 2> payloadEntries {
    {
     {1, Payload {.first = 2, .second = 3}},
     {9, Payload {.first = 4, .second = 5}},
     },
};
inline constexpr auto payloadMap = yautils::staticHash::makeMap<payloadEntries>();
static_assert(payloadMap.find(1) != nullptr and payloadMap.find(1)->second == 3);
static_assert(payloadMap.find(9) != nullptr and payloadMap.find(9)->first == 4);
static_assert(payloadMap.find(2) == nullptr);

static_assert(payloadMap.find(1) == yautils::staticHash::makeMap<payloadEntries>().find(1));

inline constexpr std::array<std::pair<unsigned, NoDefaultValue>, 2> noDefaultEntries {
    {
     {1U, NoDefaultValue {10}},
     {2U, NoDefaultValue {20}},
     },
};
inline constexpr auto noDefaultMap = yautils::staticHash::makeMap<noDefaultEntries>();
static_assert(noDefaultMap.find(1U) != nullptr and noDefaultMap.find(1U)->value == 10);
static_assert(noDefaultMap.find(2U) != nullptr and noDefaultMap.find(2U)->value == 20);
static_assert(noDefaultMap.find(3U) == nullptr);

static_assert(yautils::staticHash::maxKeys == 1024);
static_assert(yautils::staticHash::details::TableLayout<std::uint64_t, 512>::slotsCount == 512);
static_assert(yautils::staticHash::details::TableLayout<std::uint64_t, 512>::hashShift == 55);
static_assert(yautils::staticHash::details::TableLayout<std::uint64_t, 512>::home(std::uint64_t {1} << 55U, 1U) == 1);
static_assert(yautils::staticHash::details::TableLayout<std::uint64_t, 512>::next(511) == 0);

// Deliberate white-box tests: these values pin the current deterministic plan selection and tie-break.
// Update them only together with a deliberate layout change.
static_assert(yautils::staticHash::details::attemptBudget(2) == 16384U);
static_assert(yautils::staticHash::details::attemptBudget(4) == 8192U);
static_assert(yautils::staticHash::details::attemptBudget(8) == 8192U);
static_assert(yautils::staticHash::details::attemptBudget(16) == 4096U);
static_assert(yautils::staticHash::details::attemptBudget(32) == 2048U);
static_assert(yautils::staticHash::details::attemptBudget(64) == 1024U);
static_assert(yautils::staticHash::details::attemptBudget(128) == 512U);
static_assert(yautils::staticHash::details::attemptBudget(256) == 256U);
static_assert(yautils::staticHash::details::attemptBudget(512) == 128U);
static_assert(yautils::staticHash::details::attemptBudget(1024) == 64U);

inline constexpr auto phf8Entries = makeRandomEntries<8>(2);
inline constexpr auto phf8Map     = yautils::staticHash::makeMap<phf8Entries>();
static_assert(containsEveryEntry(phf8Entries, phf8Map));
static_assert(phf8Map.find(firstAbsentKey(phf8Entries)) == nullptr);
static_assert(yautils::staticHash::details::buildPlan<phf8Entries>().maxProbe == 1);
static_assert(yautils::staticHash::details::buildPlan<phf8Entries>().slotsCount == 8);

inline constexpr auto phfEntries = makeSequentialEntries<64>();
inline constexpr auto phfMap     = yautils::staticHash::makeMap<phfEntries>();
static_assert(containsEveryEntry(phfEntries, phfMap));
static_assert(noexcept(yautils::staticHash::makeMap<phfEntries>()));
static_assert(phfMap.find(firstAbsentKey(phfEntries)) == nullptr);
static_assert(noexcept(phfMap.find(0U)));
static_assert(phfMap.find(0U) == nullptr);
static_assert(yautils::staticHash::details::buildPlan<phfEntries>().maxProbe == 1);
static_assert(yautils::staticHash::details::buildPlan<phfEntries>().slotsCount == 64);

inline constexpr auto fallbackEntries = makeRandomEntries<64>(1000);
inline constexpr auto fallbackMap     = yautils::staticHash::makeMap<fallbackEntries>();
static_assert(containsEveryEntry(fallbackEntries, fallbackMap));
static_assert(fallbackMap.find(firstAbsentKey(fallbackEntries)) == nullptr);
static_assert(yautils::staticHash::details::buildPlan<fallbackEntries>().maxProbe == 2);
static_assert(yautils::staticHash::details::buildPlan<fallbackEntries>().slotsCount == 256);
// Among the maxProbe=2 candidates this tie-break chooses the lower-average layout.
static_assert(yautils::staticHash::details::buildPlan<fallbackEntries>().hashMultiplier == 10187393549020274685ULL);

inline constexpr auto entries65 = makeRandomEntries<65>(0);
inline constexpr auto map65     = yautils::staticHash::makeMap<entries65>();
static_assert(containsEveryEntry(entries65, map65));
static_assert(map65.find(firstAbsentKey(entries65)) == nullptr);
static_assert(map65.find(0U) == nullptr);
static_assert(yautils::staticHash::details::buildPlan<entries65>().maxProbe == 1);
static_assert(yautils::staticHash::details::buildPlan<entries65>().slotsCount == 512);

inline constexpr auto zeroFallbackEntries = makeZeroFallbackEntries();
inline constexpr auto zeroFallbackMap     = yautils::staticHash::makeMap<zeroFallbackEntries>();
static_assert(zeroFallbackMap.find(0U) != nullptr and *zeroFallbackMap.find(0U) == 1U);
static_assert(zeroFallbackMap.find(firstAbsentKey(zeroFallbackEntries)) == nullptr);
static_assert(yautils::staticHash::details::buildPlan<zeroFallbackEntries>().maxProbe == 2);
static_assert(yautils::staticHash::details::buildPlan<zeroFallbackEntries>().slotsCount == 256);

inline constexpr auto entries1024 = makeRandomEntries<1024>(0);
inline constexpr auto map1024     = yautils::staticHash::makeMap<entries1024>();
static_assert(containsEveryEntry(entries1024, map1024));
static_assert(map1024.find(firstAbsentKey(entries1024)) == nullptr);
static_assert(yautils::staticHash::details::buildPlan<entries1024>().maxProbe == 4);

inline constexpr auto entries256 = makeRandomEntries<256>(0);
inline constexpr auto map256     = yautils::staticHash::makeMap<entries256>();

static_assert(containsEveryEntry(entries256, map256));
static_assert(map256.find(firstAbsentKey(entries256)) == nullptr);
static_assert(yautils::staticHash::details::buildPlan<entries256>().maxProbe == 3);

inline constexpr auto shrink2BEntries = makeRandomEntries<64>(4706);
inline constexpr auto shrink2BMap     = yautils::staticHash::makeMap<shrink2BEntries>();
static_assert(containsEveryEntry(shrink2BEntries, shrink2BMap));
static_assert(yautils::staticHash::details::buildPlan<shrink2BEntries>().maxProbe == 1);
static_assert(yautils::staticHash::details::buildPlan<shrink2BEntries>().slotsCount == 128);
inline constexpr auto longChainEntries = makeLongChainEntries();
inline constexpr auto longChainPlan    = yautils::staticHash::details::BuildPlan {
    .hashMultiplier = yautils::staticHash::details::defaultMultiplier,
    .slotsCount     = 512,
    .maxProbe       = 65,
};
inline constexpr auto longChainMap =
    yautils::staticHash::details::Map<std::remove_cvref_t<decltype(longChainEntries)>, longChainPlan> {
        longChainEntries};
static_assert(longChainEntries.front().first == 233U and longChainEntries.back().first == 32838U);
static_assert(containsEveryEntry(longChainEntries, longChainMap));
static_assert(longChainMap.find(firstAbsentKey(longChainEntries)) == nullptr);
static_assert(longChainMap.find(33448U) == nullptr);  // same home slot as the 65-key chain, but not present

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
    check(zeroFallbackMap.find(0U) != nullptr and *zeroFallbackMap.find(0U) == 1U, "the bounded table supports key 0");
    check(phfMap.find(phfEntries.front().first) != nullptr, "the PHF path returns a stored value");
    check(phf8Map.find(phf8Entries.front().first) != nullptr, "PHF succeeds with a valid capacity");
    check(phfMap.find(firstAbsentKey(phfEntries)) == nullptr, "the PHF path rejects an absent key");
    check(fallbackMap.find(fallbackEntries.front().first) != nullptr, "the fallback path returns a stored value");
    check(map1024.find(entries1024.back().first) != nullptr, "the 1024-key table returns a stored value");
    check(map1024.find(firstAbsentKey(entries1024)) == nullptr, "the 1024-key table rejects an absent key");
    check(payloadMap.find(9) != nullptr and payloadMap.find(9)->second == 5, "custom value types are returned intact");
    check(longChainMap.find(longChainEntries.back().first) != nullptr, "the long-chain table returns a stored value");
}
}  // namespace

int main()
{
    testRuntime();
    if (failureCount() != 0)
    {
        return 1;
    }
    std::cout << "staticHash tests passed\n";
}
