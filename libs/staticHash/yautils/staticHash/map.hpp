#ifndef YautilsStaticHashMapHpp
#define YautilsStaticHashMapHpp

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace yautils::staticHash
{
inline constexpr std::size_t maxKeys = 1024;

namespace details
{
constexpr std::uint64_t splitMix64(std::uint64_t value) noexcept
{
    value += 0x9e3779b97f4a7c15ULL;
    value  = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value  = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    return value ^ (value >> 31U);
}

template <typename KeyT>
concept SupportedKey = std::is_integral_v<KeyT> and std::is_unsigned_v<KeyT> and not std::same_as<KeyT, bool> and
                       std::same_as<KeyT, std::remove_cv_t<KeyT>> and (sizeof(KeyT) <= sizeof(std::uint64_t));

template <typename EntriesT>
struct EntryArrayTraits
{
    static constexpr bool isEntryArray = false;
};

template <typename KeyT, typename ValueT, std::size_t entriesCount>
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
    using Traits = EntryArrayTraits<std::remove_cvref_t<decltype(entries)>>;

    std::array<typename Traits::KeyType, Traits::entryCount> sortedKeys {};
    for (std::size_t index = 0; index < sortedKeys.size(); ++index)
    {
        sortedKeys.data()[index] = entries.data()[index].first;
    }
    std::sort(sortedKeys.begin(), sortedKeys.end());
    for (std::size_t index = 1; index < sortedKeys.size(); ++index)
    {
        if (sortedKeys.data()[index] == sortedKeys.data()[index - 1])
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
    using KeyT     = Traits::KeyType;
    static_assert(SupportedKey<KeyT>,
                  "yautils::staticHash::makeMap requires a cv-unqualified unsigned integer key type up to 64 bits, "
                  "excluding bool");
    static_assert(Traits::entryCount <= maxKeys, "yautils::staticHash::makeMap supports at most maxKeys entries");
    if constexpr (SupportedKey<KeyT> and Traits::entryCount <= maxKeys)
    {
        constexpr bool keysAreDistinct = not hasDuplicateKeys<entries>();
        static_assert(keysAreDistinct, "yautils::staticHash::makeMap keys must be distinct");
        return keysAreDistinct;
    }
    else
    {
        return false;
    }
}

template <typename KeyT, std::size_t slotsCountValue>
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

template <typename LayoutT, auto entries>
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

template <typename LayoutT, auto entries>
consteval ProbeCandidate measureCandidate(std::uint64_t    hashMultiplier,
                                          const BuildPlan& best,
                                          std::size_t      bestTotalProbes) noexcept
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
            if (probes > best.maxProbe)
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
        if (candidate.maxProbe == best.maxProbe and candidate.totalProbes >= bestTotalProbes)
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

    constexpr auto baseSlots = std::bit_ceil(Traits::entryCount);
    using FourLayout         = TableLayout<KeyT, 4 * baseSlots>;
    using TwoLayout          = TableLayout<KeyT, 2 * baseSlots>;
    using OneLayout          = TableLayout<KeyT, baseSlots>;
    constexpr auto budget    = attemptBudget(Traits::entryCount);
    BuildPlan      best {
        .hashMultiplier = defaultMultiplier,
        .slotsCount     = FourLayout::slotsCount,
        .maxProbe       = std::numeric_limits<std::uint16_t>::max(),
    };
    std::size_t bestTotalProbes = std::numeric_limits<std::size_t>::max();

    for (std::uint32_t attempt = 1; attempt <= budget; ++attempt)
    {
        const auto multiplier = splitMix64((static_cast<std::uint64_t>(attempt) * 0x9e3779b97f4a7c15ULL) + 77U) | 1U;
        if (best.maxProbe != 1)
        {
            const auto candidate = measureCandidate<FourLayout, entries>(multiplier, best, bestTotalProbes);
            if (not candidate.complete)
            {
                continue;
            }
            if (candidate.maxProbe < best.maxProbe or
                (candidate.maxProbe == best.maxProbe and candidate.totalProbes < bestTotalProbes))
            {
                best.maxProbe       = candidate.maxProbe;
                best.hashMultiplier = multiplier;
                best.slotsCount     = FourLayout::slotsCount;
                bestTotalProbes     = candidate.totalProbes;
            }
        }
        if (best.maxProbe != 1 or not isPerfectLayout<TwoLayout, entries>(multiplier))
        {
            continue;
        }
        best.hashMultiplier = multiplier;
        best.slotsCount     = TwoLayout::slotsCount;
        if (isPerfectLayout<OneLayout, entries>(multiplier))
        {
            best.slotsCount = OneLayout::slotsCount;
            break;
        }
    }
    return best;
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

template <typename KeyT, typename ValueT>
struct EmptyMap : NonCopyableTable
{
    // API consistency: every table plan exposes find as an instance method.
    // cppcheck-suppress functionStatic
    [[nodiscard]] constexpr const ValueT* find(KeyT) const noexcept { return nullptr; }
};

template <typename KeyT, typename ValueT>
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

template <typename EntriesT, BuildPlan plan>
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

    std::array<Slot, Layout::slotsCount> slots {};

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

template <typename EntriesT, BuildPlan plan>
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
