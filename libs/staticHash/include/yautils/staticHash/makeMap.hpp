#ifndef YautilsStaticHashMakeMapHpp
#define YautilsStaticHashMakeMapHpp

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

#include "yautils/staticHash/maxKeys.hpp"

namespace yautils::staticHash
{
namespace details
{
constexpr std::uint64_t splitMix64(std::uint64_t value) noexcept
{
    value += 0x9e3779b97f4a7c15ULL;
    value  = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value  = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

template <class KeyT>
concept SupportedKey = std::is_integral_v<KeyT> and std::is_unsigned_v<KeyT> and not std::same_as<KeyT, bool> and
                       std::same_as<KeyT, std::remove_cv_t<KeyT>> and (sizeof(KeyT) <= sizeof(std::uint64_t));

template <class ValueT>
concept SupportedValue = std::is_default_constructible_v<ValueT> and std::is_copy_constructible_v<ValueT> and
                         std::is_copy_assignable_v<ValueT>;

template <class ValueT>
consteval bool valueOperationsAreConstexpr(ValueT first, ValueT second) noexcept
{
    [[maybe_unused]] ValueT copy = first;
    first                        = second;
    return true;
}

template <class EntriesT>
struct EntryArrayTraits
{
    static constexpr bool isEntryArray = false;
};

template <class KeyT, class ValueT, std::size_t entriesCount>
struct EntryArrayTraits<std::array<std::pair<KeyT, ValueT>, entriesCount>>
{
    using KeyType   = KeyT;
    using ValueType = ValueT;

    static constexpr bool        isEntryArray = true;
    static constexpr std::size_t entryCount   = entriesCount;
};

template <auto entries>
consteval bool hasDuplicateKeys() noexcept
{
    auto sorted = entries;
    std::sort(sorted.begin(), sorted.end(), [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });
    for (std::size_t i = 1; i < sorted.size(); ++i)
    {
        if (sorted.data()[i].first == sorted.data()[i - 1].first)
        {
            return true;
        }
    }
    return false;
}

template <auto entries>
consteval bool validateEntries() noexcept
{
    using EntriesT = std::remove_cvref_t<decltype(entries)>;
    using Traits   = EntryArrayTraits<EntriesT>;
    if constexpr (not Traits::isEntryArray)
    {
        static_assert(Traits::isEntryArray,
                      "yautils::staticHash::makeMap<entries> requires std::array<std::pair<KeyT, ValueT>, N>");
        return false;
    }
    else
    {
        using KeyT   = Traits::KeyType;
        using ValueT = Traits::ValueType;
        static_assert(SupportedKey<KeyT>,
                      "yautils::staticHash::makeMap requires a cv-unqualified unsigned integer key type up to 64 bits, "
                      "excluding bool");
        static_assert(
            SupportedValue<ValueT>,
            "yautils::staticHash::makeMap values must be default-constructible, copyable and copy-assignable");
        static_assert(Traits::entryCount <= maxKeys, "yautils::staticHash::makeMap supports at most maxKeys entries");
        if constexpr (SupportedKey<KeyT> and SupportedValue<ValueT> and Traits::entryCount <= maxKeys)
        {
            static_assert(valueOperationsAreConstexpr(ValueT {}, ValueT {}),
                          "yautils::staticHash::makeMap values must support constexpr default construction, copying "
                          "and copy assignment");
            constexpr bool keysAreDistinct = not hasDuplicateKeys<entries>();
            static_assert(keysAreDistinct, "yautils::staticHash::makeMap keys must be distinct");
            return keysAreDistinct;
        }
        else
        {
            return false;
        }
    }
}

template <class KeyT, std::size_t slotsCountValue>
struct TableLayout
{
    static constexpr std::size_t slotsCount = slotsCountValue;
    static_assert(std::has_single_bit(slotsCount));

    static constexpr unsigned hashShift =
        static_cast<unsigned>(64 - std::countr_zero(static_cast<std::uint64_t>(slotsCount)));

    [[nodiscard]] static constexpr std::size_t home(KeyT key, std::uint64_t hashMultiplier) noexcept
    {
        return static_cast<std::size_t>((static_cast<std::uint64_t>(key) * hashMultiplier) >> hashShift);
    }

    [[nodiscard]] static constexpr std::size_t next(std::size_t slot) noexcept { return (slot + 1) & (slotsCount - 1); }
};

constexpr std::uint64_t defaultMultiplier = 0x9e3779b97f4a7c15ULL;

struct BuildPlan
{
    std::uint64_t hashMultiplier {};
    std::size_t   slotsCount {};
    std::uint16_t maxProbe {};
};

// Calibrated to Clang's default 1048576 constexpr steps.
// Precondition: 2 <= entryCount <= maxKeys; makeMap validates it before calling.
consteval std::uint32_t attemptBudget(std::size_t entryCount) noexcept
{
    constexpr std::array<std::uint32_t, 10> budgets {
        16384,
        8192,
        8192,
        4096,
        2048,
        1024,
        512,
        256,
        128,
        64,
    };
    const auto  index       = std::countr_zero(std::bit_ceil(entryCount));
    const auto* budgetTable = budgets.data();
    return budgetTable[static_cast<std::size_t>(index - 1)];
}

template <class LayoutT, auto entries>
consteval bool isPerfectLayout(std::uint64_t hashMultiplier) noexcept
{
    std::array<std::uint8_t, LayoutT::slotsCount> used {};
    for (const auto& entry : entries)
    {
        const auto index = LayoutT::home(entry.first, hashMultiplier);
        if (used.data()[index] != 0)
        {
            return false;
        }
        used.data()[index] = 1;
    }
    return true;
}

struct ProbeCandidate
{
    bool          complete {};
    std::uint16_t maxProbe {};
    std::size_t   totalProbes {};
};

template <class LayoutT, auto entries>
consteval ProbeCandidate measureCandidate(std::uint64_t hashMultiplier,
                                          std::uint16_t bestMaxProbe,
                                          std::size_t   bestTotalProbes) noexcept
{
    std::array<std::uint8_t, LayoutT::slotsCount> used {};
    ProbeCandidate                                candidate {.complete = true};
    for (const auto& entry : entries)
    {
        auto          index  = LayoutT::home(entry.first, hashMultiplier);
        std::uint16_t probes = 1;
        while (used.data()[index] != 0)
        {
            index = LayoutT::next(index);
            ++probes;
            if (probes > bestMaxProbe)
            {
                return {.complete = false};
            }
        }
        used.data()[index]     = 1;
        candidate.totalProbes += probes;
        // std::max would push the N=1024 search past Clang's default constexpr step limit.
        // NOLINTNEXTLINE(readability-use-std-min-max)
        if (probes > candidate.maxProbe)
        {
            candidate.maxProbe = probes;
        }
        if (candidate.maxProbe == bestMaxProbe and candidate.totalProbes >= bestTotalProbes)
        {
            return {.complete = false};
        }
    }
    return candidate;
}

template <auto entries>
consteval BuildPlan buildPlan() noexcept
{
    using EntriesT = std::remove_cvref_t<decltype(entries)>;
    using Traits   = EntryArrayTraits<EntriesT>;
    using KeyT     = Traits::KeyType;

    constexpr auto baseSlots       = std::bit_ceil(Traits::entryCount);
    using FourLayout               = TableLayout<KeyT, 4 * baseSlots>;
    using TwoLayout                = TableLayout<KeyT, 2 * baseSlots>;
    using OneLayout                = TableLayout<KeyT, baseSlots>;
    constexpr auto budget          = attemptBudget(Traits::entryCount);
    std::uint64_t  bestMultiplier  = defaultMultiplier;
    std::size_t    bestSlotsCount  = FourLayout::slotsCount;
    std::uint16_t  bestMaxProbe    = std::numeric_limits<std::uint16_t>::max();
    std::size_t    bestTotalProbes = std::numeric_limits<std::size_t>::max();

    for (std::uint32_t attempt = 1; attempt <= budget; ++attempt)
    {
        const auto multiplier = splitMix64((static_cast<std::uint64_t>(attempt) * 0x9e3779b97f4a7c15ULL) + 77U) | 1U;
        if (bestMaxProbe != 1)
        {
            const auto candidate = measureCandidate<FourLayout, entries>(multiplier, bestMaxProbe, bestTotalProbes);
            if (not candidate.complete)
            {
                continue;
            }
            if (candidate.maxProbe < bestMaxProbe or
                (candidate.maxProbe == bestMaxProbe and candidate.totalProbes < bestTotalProbes))
            {
                bestMaxProbe    = candidate.maxProbe;
                bestMultiplier  = multiplier;
                bestSlotsCount  = FourLayout::slotsCount;
                bestTotalProbes = candidate.totalProbes;
            }
        }
        if (bestMaxProbe != 1 or not isPerfectLayout<TwoLayout, entries>(multiplier))
        {
            continue;
        }
        bestMultiplier = multiplier;
        bestSlotsCount = TwoLayout::slotsCount;
        if (isPerfectLayout<OneLayout, entries>(multiplier))
        {
            bestSlotsCount = OneLayout::slotsCount;
            break;
        }
    }
    return BuildPlan {.hashMultiplier = bestMultiplier, .slotsCount = bestSlotsCount, .maxProbe = bestMaxProbe};
}

struct NonCopyableTable
{
    constexpr NonCopyableTable() noexcept = default;

    NonCopyableTable(const NonCopyableTable&)            = delete;
    NonCopyableTable& operator=(const NonCopyableTable&) = delete;
    NonCopyableTable(NonCopyableTable&&)                 = delete;
    NonCopyableTable& operator=(NonCopyableTable&&)      = delete;
    constexpr ~NonCopyableTable() noexcept               = default;
};

template <class KeyT, class ValueT>
struct EmptyMap : NonCopyableTable
{
    // API consistency: every table plan exposes find as an instance method.
    // cppcheck-suppress functionStatic
    [[nodiscard]] constexpr const ValueT* find(KeyT) const noexcept { return nullptr; }
};

template <class KeyT, class ValueT>
class SingletonMap : public NonCopyableTable
{
public:
    constexpr SingletonMap(KeyT selectedKey, const ValueT* selectedValue) noexcept
        : key(selectedKey)
        , value(selectedValue)
    {
    }

    [[nodiscard]] constexpr const ValueT* find(KeyT query) const noexcept { return query == key ? value : nullptr; }

private:
    KeyT          key {};
    const ValueT* value {};
};

template <class EntriesT, BuildPlan plan>
class Map : public NonCopyableTable
{
    using Traits = EntryArrayTraits<EntriesT>;
    using KeyT   = Traits::KeyType;
    using ValueT = Traits::ValueType;
    using Layout = TableLayout<KeyT, plan.slotsCount>;

    static_assert(plan.maxProbe > 0);
    static_assert(plan.maxProbe == 1 or Layout::slotsCount > Traits::entryCount);
    static_assert(plan.maxProbe != 1 or Layout::slotsCount >= Traits::entryCount);

    struct Slot
    {
        KeyT          key {};
        const ValueT* value {};
    };

    alignas(64) std::array<Slot, Layout::slotsCount> slots {};

public:
    explicit constexpr Map(const EntriesT& entries) noexcept
    {
        auto* data = slots.data();
        for (const auto& entry : entries)
        {
            auto index = Layout::home(entry.first, plan.hashMultiplier);
            while (data[index].value != nullptr)
            {
                index = Layout::next(index);
            }
            data[index].key   = entry.first;
            data[index].value = &entry.second;
        }
    }

    [[nodiscard]] constexpr const ValueT* find(KeyT key) const noexcept
    {
        auto index = Layout::home(key, plan.hashMultiplier);
        for (std::uint16_t probe = 0; probe < plan.maxProbe; ++probe)
        {
            const auto& slot = slots.data()[index];
            if (slot.key == key)
            {
                return slot.value;
            }
            index = Layout::next(index);
        }
        return nullptr;
    }
};

template <class EntriesT, BuildPlan plan>
[[nodiscard]] consteval auto makeTable(const EntriesT& entries) noexcept
{
    using Traits = EntryArrayTraits<EntriesT>;
    using KeyT   = Traits::KeyType;
    using ValueT = Traits::ValueType;

    if constexpr (Traits::entryCount == 0)
    {
        return EmptyMap<KeyT, ValueT> {};
    }
    else if constexpr (Traits::entryCount == 1)
    {
        return SingletonMap<KeyT, ValueT> {entries.front().first, &entries.front().second};
    }
    else
    {
        return Map<EntriesT, plan> {entries};
    }
}
}  // namespace details

template <auto entries>
[[nodiscard]] consteval auto makeMap() noexcept
{
    using EntriesT = std::remove_cvref_t<decltype(entries)>;
    using Traits   = details::EntryArrayTraits<EntriesT>;
    if constexpr (not Traits::isEntryArray)
    {
        static_assert(Traits::isEntryArray,
                      "yautils::staticHash::makeMap<entries> requires std::array<std::pair<KeyT, ValueT>, N>");
        return details::EmptyMap<unsigned int, unsigned int> {};
    }
    else
    {
        using KeyT   = Traits::KeyType;
        using ValueT = Traits::ValueType;
        if constexpr (details::validateEntries<entries>())
        {
            if constexpr (Traits::entryCount >= 2)
            {
                constexpr auto plan = details::buildPlan<entries>();
                return details::makeTable<EntriesT, plan>(entries);
            }
            else
            {
                return details::makeTable<EntriesT, details::BuildPlan {}>(entries);
            }
        }
        else
        {
            return details::EmptyMap<KeyT, ValueT> {};
        }
    }
}
}  // namespace yautils::staticHash

#endif
