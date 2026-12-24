#ifndef YautilsStaticHashHpp
#define YautilsStaticHashHpp

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace yautils
{
inline constexpr std::size_t maxKeys = 1024;

namespace staticHashDetail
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
    if constexpr (entries.size() < 2)
    {
        return false;
    }
    else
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
}

template <auto entries>
consteval bool validateEntries() noexcept
{
    using EntriesT = std::remove_cvref_t<decltype(entries)>;
    using Traits   = EntryArrayTraits<EntriesT>;
    if constexpr (not Traits::isEntryArray)
    {
        static_assert(Traits::isEntryArray,
                      "yautils::makeMap<entries> requires std::array<std::pair<KeyT, ValueT>, N>");
        return false;
    }
    else
    {
        using KeyT   = Traits::KeyType;
        using ValueT = Traits::ValueType;
        static_assert(
            SupportedKey<KeyT>,
            "yautils::makeMap requires a cv-unqualified unsigned integer key type up to 64 bits, excluding bool");
        static_assert(SupportedValue<ValueT>,
                      "yautils::makeMap values must be default-constructible, copyable and copy-assignable");
        static_assert(Traits::entryCount <= maxKeys, "yautils::makeMap supports at most maxKeys entries");
        if constexpr (SupportedKey<KeyT> and SupportedValue<ValueT> and Traits::entryCount <= maxKeys)
        {
            static_assert(
                valueOperationsAreConstexpr(ValueT {}, ValueT {}),
                "yautils::makeMap values must support constexpr default construction, copying and copy assignment");
            constexpr bool keysAreDistinct = not hasDuplicateKeys<entries>();
            static_assert(keysAreDistinct, "yautils::makeMap keys must be distinct");
            return keysAreDistinct;
        }
        else
        {
            return false;
        }
    }
}

template <class KeyT, std::size_t entryCount>
struct TableLayout
{
    static constexpr std::size_t slotsCount = 4 * std::bit_ceil(entryCount);
    static_assert(slotsCount > entryCount);
    static_assert(std::has_single_bit(slotsCount));

    static constexpr unsigned hashShift =
        static_cast<unsigned>(64 - std::countr_zero(static_cast<std::uint64_t>(slotsCount)));

    [[nodiscard]] static constexpr std::size_t home(KeyT key, std::uint64_t hashMultiplier) noexcept
    {
        return static_cast<std::size_t>((static_cast<std::uint64_t>(key) * hashMultiplier) >> hashShift);
    }

    [[nodiscard]] static constexpr std::size_t next(std::size_t slot) noexcept { return (slot + 1) & (slotsCount - 1); }
};

constexpr std::uint64_t swissMix = 0x9e3779b97f4a7c15ULL;

struct BuildPlan
{
    bool          isPerfect {};
    std::uint64_t hashMultiplier {};
};

// Calibrated to Clang's default 1048576 constexpr steps for 4 * bit_ceil(N) slots.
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

template <auto entries>
consteval BuildPlan buildPlan() noexcept
{
    using EntriesT = std::remove_cvref_t<decltype(entries)>;
    using Traits   = EntryArrayTraits<EntriesT>;
    using KeyT     = Traits::KeyType;
    using Layout   = TableLayout<KeyT, Traits::entryCount>;

    constexpr auto budget = attemptBudget(Traits::entryCount);

    std::size_t   bestProbes     = std::numeric_limits<std::size_t>::max();
    std::uint64_t bestMultiplier = swissMix;

    for (std::uint32_t attempt = 1; attempt <= budget; ++attempt)
    {
        const auto multiplier = splitMix64((static_cast<std::uint64_t>(attempt) * 0x9e3779b97f4a7c15ULL) + 77U) | 1U;
        std::array<std::uint8_t, Layout::slotsCount> used {};
        std::size_t                                  totalProbes = 0;
        for (const auto& entry : entries)
        {
            auto        index  = Layout::home(entry.first, multiplier);
            std::size_t probes = 1;
            while (used.data()[index] != 0)
            {
                index = Layout::next(index);
                ++probes;
            }
            used.data()[index]  = 1;
            totalProbes        += probes;
        }
        if (totalProbes == Traits::entryCount)
        {
            return BuildPlan {.isPerfect = true, .hashMultiplier = multiplier};
        }
        if (totalProbes < bestProbes)
        {
            bestProbes     = totalProbes;
            bestMultiplier = multiplier;
        }
    }
    return BuildPlan {.isPerfect = false, .hashMultiplier = bestMultiplier};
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
class PointerSwissMap : public NonCopyableTable
{
    using Traits = EntryArrayTraits<EntriesT>;
    using KeyT   = Traits::KeyType;
    using ValueT = Traits::ValueType;
    using Layout = TableLayout<KeyT, Traits::entryCount>;

    struct Slot
    {
        KeyT          key {};
        const ValueT* value {};
    };

    alignas(64) std::array<Slot, Layout::slotsCount> slots {};

public:
    explicit constexpr PointerSwissMap(const EntriesT& entries) noexcept
    {
        auto* data = slots.data();
        for (const auto& entry : entries)
        {
            auto index = Layout::home(entry.first, plan.hashMultiplier);
            if constexpr (not plan.isPerfect)
            {
                while (data[index].value != nullptr)
                {
                    index = Layout::next(index);
                }
            }
            data[index].key   = entry.first;
            data[index].value = &entry.second;
        }
    }

    [[nodiscard]] constexpr const ValueT* find(KeyT key) const noexcept
    {
        auto index = Layout::home(key, plan.hashMultiplier);
        if constexpr (plan.isPerfect)
        {
            const auto& slot = slots.data()[index];
            return slot.key == key ? slot.value : nullptr;
        }
        else
        {
            for (;;)
            {
                const auto& slot = slots.data()[index];
                if (slot.value == nullptr)
                {
                    return nullptr;
                }
                if (slot.key == key)
                {
                    return slot.value;
                }
                index = Layout::next(index);
            }
        }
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
        return PointerSwissMap<EntriesT, plan> {entries};
    }
}
}  // namespace staticHashDetail

template <auto entries>
[[nodiscard]] consteval auto makeMap() noexcept
{
    using EntriesT = std::remove_cvref_t<decltype(entries)>;
    using Traits   = staticHashDetail::EntryArrayTraits<EntriesT>;
    if constexpr (not Traits::isEntryArray)
    {
        static_assert(Traits::isEntryArray,
                      "yautils::makeMap<entries> requires std::array<std::pair<KeyT, ValueT>, N>");
        return staticHashDetail::EmptyMap<unsigned int, unsigned int> {};
    }
    else
    {
        using KeyT   = Traits::KeyType;
        using ValueT = Traits::ValueType;
        if constexpr (staticHashDetail::validateEntries<entries>())
        {
            if constexpr (Traits::entryCount >= 2)
            {
                constexpr auto plan = staticHashDetail::buildPlan<entries>();
                return staticHashDetail::makeTable<EntriesT, plan>(entries);
            }
            else
            {
                return staticHashDetail::makeTable<EntriesT, staticHashDetail::BuildPlan {}>(entries);
            }
        }
        else
        {
            return staticHashDetail::EmptyMap<KeyT, ValueT> {};
        }
    }
}
}  // namespace yautils

#endif
