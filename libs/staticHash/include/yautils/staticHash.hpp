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

#ifndef YAUTILS_STATIC_HASH_MAX_KEYS
    #error "yautils::staticHash requires YAUTILS_STATIC_HASH_MAX_KEYS; link the cpp_utils::staticHash CMake target"
#endif

namespace yautils::staticHash
{
inline constexpr std::size_t maxKeys = YAUTILS_STATIC_HASH_MAX_KEYS;

#undef YAUTILS_STATIC_HASH_MAX_KEYS

namespace detail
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
struct EntryTraits;

template <class KeyT, class ValueT, std::size_t Size>
struct EntryTraits<std::array<std::pair<KeyT, ValueT>, Size>>
{
    using KeyType                           = KeyT;
    using ValueType                         = ValueT;
    static constexpr std::size_t entryCount = Size;
};

template <class EntriesT>
inline constexpr bool isEntryArray = false;

template <class KeyT, class ValueT, std::size_t Size>
inline constexpr bool isEntryArray<std::array<std::pair<KeyT, ValueT>, Size>> = true;

template <auto entries>  // NOLINT(readability-identifier-naming)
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

template <std::size_t slotsCount>  // NOLINT(readability-identifier-naming)
consteval unsigned hashShiftFor() noexcept
{
    static_assert(slotsCount >= 2 and std::has_single_bit(slotsCount));
    return static_cast<unsigned>(64 - std::countr_zero(static_cast<std::uint64_t>(slotsCount)));
}

constexpr std::uint64_t swissMix = 0x9e3779b97f4a7c15ULL;

struct BuildPlan
{
    bool          isPerfect {};
    std::size_t   slotsCount {};
    std::uint64_t hashMultiplier {};
};

// Calibrated to Clang's default 1048576 constexpr steps for 4 * bit_ceil(N) slots.
consteval std::uint32_t attemptBudget(std::size_t entrysCount) noexcept
{
    const auto base = std::bit_ceil(entrysCount);
    if (base <= 1)
    {
        return 0;
    }
    if (base == 2)
    {
        return 16384;
    }
    if (base == 4)
    {
        return 8192;
    }
    if (base <= 1024)
    {
        return static_cast<std::uint32_t>(65536 / base);
    }
    return 0;
}

template <auto entries>  // NOLINT(readability-identifier-naming)
consteval BuildPlan buildPlan() noexcept
{
    constexpr auto entrysCount = entries.size();
    constexpr auto slotsCount  = 4 * std::bit_ceil(entrysCount);
    constexpr auto budget      = attemptBudget(entrysCount);
    constexpr auto hashShift   = hashShiftFor<slotsCount>();

    std::size_t   bestProbes     = std::numeric_limits<std::size_t>::max();
    std::uint64_t bestMultiplier = swissMix;

    for (std::uint32_t attempt = 1; attempt <= budget; ++attempt)
    {
        const auto multiplier = splitMix64((static_cast<std::uint64_t>(attempt) * 0x9e3779b97f4a7c15ULL) + 77U) | 1U;
        std::array<std::uint8_t, slotsCount> used {};
        std::size_t                          totalProbes = 0;
        for (const auto& entry : entries)
        {
            auto index = static_cast<std::size_t>((static_cast<std::uint64_t>(entry.first) * multiplier) >> hashShift);
            std::size_t probes = 1;
            while (used.data()[index] != 0)
            {
                index = (index + 1) & (slotsCount - 1);
                ++probes;
            }
            used.data()[index]  = 1;
            totalProbes        += probes;
        }
        if (totalProbes == entrysCount)
        {
            return BuildPlan {.isPerfect = true, .slotsCount = slotsCount, .hashMultiplier = multiplier};
        }
        if (totalProbes < bestProbes)
        {
            bestProbes     = totalProbes;
            bestMultiplier = multiplier;
        }
    }
    return BuildPlan {.isPerfect = false, .slotsCount = slotsCount, .hashMultiplier = bestMultiplier};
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

template <class KeyT,
          class ValueT,
          std::size_t   entrysCount,     // NOLINT(readability-identifier-naming)
          std::size_t   slotsCount,      // NOLINT(readability-identifier-naming)
          std::uint64_t hashMultiplier,  // NOLINT(readability-identifier-naming)
          bool          isPerfect>       // NOLINT(readability-identifier-naming)
class PointerSwissMap : public NonCopyableTable
{
    static_assert(slotsCount > entrysCount);
    static_assert(std::has_single_bit(slotsCount));
    static_assert(slotsCount == 4 * std::bit_ceil(entrysCount));

    struct Slot
    {
        KeyT          key {};
        const ValueT* value {};
    };

    static constexpr unsigned hashShift = hashShiftFor<slotsCount>();
    alignas(64) std::array<Slot, slotsCount> slots {};

public:
    explicit constexpr PointerSwissMap(const std::array<std::pair<KeyT, ValueT>, entrysCount>& entries) noexcept
    {
        auto* data = slots.data();
        for (const auto& entry : entries)
        {
            auto index =
                static_cast<std::size_t>((static_cast<std::uint64_t>(entry.first) * hashMultiplier) >> hashShift);
            if constexpr (not isPerfect)
            {
                while (data[index].value != nullptr)
                {
                    index = (index + 1) & (slotsCount - 1);
                }
            }
            data[index].key   = entry.first;
            data[index].value = &entry.second;
        }
    }

    [[nodiscard]] constexpr const ValueT* find(KeyT key) const noexcept
    {
        auto index = static_cast<std::size_t>((static_cast<std::uint64_t>(key) * hashMultiplier) >> hashShift);
        if constexpr (isPerfect)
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
                index = (index + 1) & (slotsCount - 1);
            }
        }
    }
};
}  // namespace detail

template <auto entries>  // NOLINT(readability-identifier-naming)
[[nodiscard]] consteval auto makeMap() noexcept
{
    using EntriesT = std::remove_cvref_t<decltype(entries)>;
    if constexpr (not detail::isEntryArray<EntriesT>)
    {
        static_assert(detail::isEntryArray<EntriesT>,
                      "yautils::staticHash::makeMap<entries> requires std::array<std::pair<KeyT, ValueT>, N>");
        return detail::EmptyMap<unsigned int, unsigned int> {};
    }
    else
    {
        using Traits        = detail::EntryTraits<EntriesT>;
        using KeyT          = Traits::KeyType;
        using ValueT        = Traits::ValueType;
        constexpr auto size = Traits::entryCount;

        static_assert(
            detail::SupportedKey<KeyT>,
            "yautils::staticHash requires a cv-unqualified unsigned integer key type up to 64 bits, excluding bool");
        static_assert(detail::SupportedValue<ValueT>,
                      "yautils::staticHash values must be default-constructible, copyable and copy-assignable");
        static_assert(size <= maxKeys, "yautils::staticHash supports at most maxKeys entries");

        if constexpr (detail::SupportedKey<KeyT> and detail::SupportedValue<ValueT> and size <= maxKeys)
        {
            static_assert(
                detail::valueOperationsAreConstexpr(ValueT {}, ValueT {}),
                "yautils::staticHash values must support constexpr default construction, copying and copy assignment");
            constexpr bool keysAreDistinct = not detail::hasDuplicateKeys<entries>();
            static_assert(keysAreDistinct, "yautils::staticHash keys must be distinct");

            if constexpr (keysAreDistinct)
            {
                if constexpr (size == 0)
                {
                    return detail::EmptyMap<KeyT, ValueT> {};
                }
                else if constexpr (size == 1)
                {
                    return detail::SingletonMap<KeyT, ValueT> {entries.front().first, &entries.front().second};
                }
                else
                {
                    constexpr auto plan = detail::buildPlan<entries>();
                    return detail::
                        PointerSwissMap<KeyT, ValueT, size, plan.slotsCount, plan.hashMultiplier, plan.isPerfect> {
                            entries,
                        };
                }
            }
            else
            {
                return detail::EmptyMap<KeyT, ValueT> {};
            }
        }
        else
        {
            return detail::EmptyMap<KeyT, ValueT> {};
        }
    }
}

}  // namespace yautils::staticHash

#endif
