#ifndef YautilsStaticHashHpp
#define YautilsStaticHashHpp

#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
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

template <auto Entries>
consteval bool hasDuplicateKeys() noexcept
{
    for (std::size_t i = 0; i < Entries.size(); ++i)
    {
        for (std::size_t j = 0; j < i; ++j)
        {
            if (Entries.data()[i].first == Entries.data()[j].first)
            {
                return true;
            }
        }
    }
    return false;
}

template <std::size_t Slots>
consteval unsigned shiftFor() noexcept
{
    static_assert(Slots >= 2 and std::has_single_bit(Slots));
    return static_cast<unsigned>(64 - std::countr_zero(static_cast<std::uint64_t>(Slots)));
}

struct SeedResult
{
    bool          found {};
    std::uint64_t multiplier {};
};

template <auto Entries, std::size_t Slots>
consteval SeedResult findSeed(std::uint32_t maxAttempts) noexcept
{
    for (std::uint32_t attempt = 1; attempt <= maxAttempts; ++attempt)
    {
        const auto multiplier = splitMix64((static_cast<std::uint64_t>(attempt) * 0x9e3779b97f4a7c15ULL) + 77U) | 1U;
        std::array<std::uint8_t, Slots> used {};
        bool                            okay = true;
        for (const auto& entry : Entries)
        {
            const auto index =
                static_cast<std::size_t>((static_cast<std::uint64_t>(entry.first) * multiplier) >> shiftFor<Slots>());
            if (used.data()[index] != 0)
            {
                okay = false;
                break;
            }
            used.data()[index] = 1;
        }
        if (okay)
        {
            return SeedResult {.found = true, .multiplier = multiplier};
        }
    }
    return {};
}

enum class PlanKind : unsigned char
{
    Perfect,
    Swiss,
};

struct BuildPlan
{
    PlanKind      kind {};
    std::size_t   slots {};
    std::uint64_t multiplier {};
};

consteval std::uint32_t attemptBudget(std::size_t size, std::size_t tier) noexcept
{
    if (tier == 0)
    {
        return 256;
    }
    if (tier == 1)
    {
        return 1024;
    }
    if (size <= 8)
    {
        return 2816;
    }
    if (size <= 16)
    {
        return 3072;
    }
    return 4096;
}

template <auto Entries, std::size_t Tier>
consteval BuildPlan planFromTier() noexcept
{
    constexpr auto base   = std::bit_ceil(Entries.size());
    constexpr auto slots  = base << Tier;
    constexpr auto budget = attemptBudget(Entries.size(), Tier);
    constexpr auto seed   = findSeed<Entries, slots>(budget);
    if constexpr (seed.found)
    {
        return BuildPlan {.kind = PlanKind::Perfect, .slots = slots, .multiplier = seed.multiplier};
    }
    else if constexpr (Tier < 2)
    {
        return planFromTier<Entries, Tier + 1>();
    }
    else
    {
        return BuildPlan {.kind = PlanKind::Swiss, .slots = base << 2U, .multiplier = 0};
    }
}

template <auto Entries>
consteval BuildPlan buildPlan() noexcept
{
    if constexpr (Entries.size() <= 8)
    {
        return planFromTier<Entries, 0>();
    }
    else if constexpr (Entries.size() <= 16)
    {
        return planFromTier<Entries, 1>();
    }
    else
    {
        return planFromTier<Entries, 2>();
    }
}

constexpr std::uint64_t swissMix = 0x9e3779b97f4a7c15ULL;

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
struct SingletonMap : NonCopyableTable
{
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

template <class KeyT, class ValueT, std::size_t Size, std::size_t Slots>
struct PerfectMap : NonCopyableTable
{
    struct Slot
    {
        KeyT          key {};
        const ValueT* value {};
    };

private:
    alignas(64) std::array<Slot, Slots> slots {};
    std::uint64_t multiplier {};

public:
    constexpr PerfectMap(const std::array<std::pair<KeyT, ValueT>, Size>& entries,
                         std::uint64_t                                    selectedMultiplier) noexcept
        : multiplier(selectedMultiplier)
    {
        auto* data = slots.data();
        for (const auto& entry : entries)
        {
            const auto index =
                static_cast<std::size_t>((static_cast<std::uint64_t>(entry.first) * multiplier) >> shiftFor<Slots>());
            data[index].key   = entry.first;
            data[index].value = &entry.second;
        }
    }

    [[nodiscard]] constexpr const ValueT* find(KeyT key) const noexcept
    {
        const auto index =
            static_cast<std::size_t>((static_cast<std::uint64_t>(key) * multiplier) >> shiftFor<Slots>());
        const auto& slot = slots.data()[index];
        return slot.key == key ? slot.value : nullptr;
    }
};

template <class KeyT, class ValueT, std::size_t Size, std::size_t Slots>
struct PointerSwissMap : NonCopyableTable
{
    static_assert(Slots > Size);
    static_assert(std::has_single_bit(Slots));

    struct Slot
    {
        KeyT          key {};
        const ValueT* value {};
    };

private:
    alignas(64) std::array<Slot, Slots> slots {};

public:
    explicit constexpr PointerSwissMap(const std::array<std::pair<KeyT, ValueT>, Size>& entries) noexcept
    {
        auto* data = slots.data();
        for (const auto& entry : entries)
        {
            auto index =
                static_cast<std::size_t>((static_cast<std::uint64_t>(entry.first) * swissMix) >> shiftFor<Slots>());
            for (;;)
            {
                if (data[index].value == nullptr)
                {
                    data[index].key   = entry.first;
                    data[index].value = &entry.second;
                    break;
                }
                index = (index + 1) & (Slots - 1);
            }
        }
    }

    [[nodiscard]] constexpr const ValueT* find(KeyT key) const noexcept
    {
        auto index = static_cast<std::size_t>((static_cast<std::uint64_t>(key) * swissMix) >> shiftFor<Slots>());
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
            index = (index + 1) & (Slots - 1);
        }
    }
};

template <class KeyT, class ValueT, std::size_t Size, std::size_t Slots>
struct SwissMap : NonCopyableTable
{
    static_assert(Slots > Size);
    static_assert(std::has_single_bit(Slots));

private:
    alignas(64) std::array<std::uint8_t, Slots> control {};
    alignas(64) std::array<KeyT, Slots> keys {};
    alignas(64) std::array<ValueT, Slots> values {};

public:
    explicit constexpr SwissMap(const std::array<std::pair<KeyT, ValueT>, Size>& entries) noexcept
    {
        auto* controlData = control.data();
        auto* keysData    = keys.data();
        auto* valuesData  = values.data();
        for (const auto& entry : entries)
        {
            auto index =
                static_cast<std::size_t>((static_cast<std::uint64_t>(entry.first) * swissMix) >> shiftFor<Slots>());
            for (;;)
            {
                if (controlData[index] == 0)
                {
                    controlData[index] = 1;
                    keysData[index]    = entry.first;
                    valuesData[index]  = entry.second;
                    break;
                }
                index = (index + 1) & (Slots - 1);
            }
        }
    }

    [[nodiscard]] constexpr const ValueT* find(KeyT key) const noexcept
    {
        auto        index = static_cast<std::size_t>((static_cast<std::uint64_t>(key) * swissMix) >> shiftFor<Slots>());
        const auto* controlData = control.data();
        const auto* keysData    = keys.data();
        const auto* valuesData  = values.data();
        for (;;)
        {
            if (controlData[index] == 0)
            {
                return nullptr;
            }
            if (keysData[index] == key)
            {
                return &valuesData[index];
            }
            index = (index + 1) & (Slots - 1);
        }
    }
};
}  // namespace detail

template <auto Entries>
[[nodiscard]] consteval auto makeMap() noexcept
{
    using EntriesT = std::remove_cvref_t<decltype(Entries)>;
    if constexpr (not detail::isEntryArray<EntriesT>)
    {
        static_assert(detail::isEntryArray<EntriesT>,
                      "yautils::staticHash::makeMap<Entries> requires std::array<std::pair<KeyT, ValueT>, N>");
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
            constexpr bool keysAreDistinct = not detail::hasDuplicateKeys<Entries>();
            static_assert(keysAreDistinct, "yautils::staticHash keys must be distinct");

            if constexpr (keysAreDistinct)
            {
                if constexpr (size == 0)
                {
                    return detail::EmptyMap<KeyT, ValueT> {};
                }
                else if constexpr (size == 1)
                {
                    return detail::SingletonMap<KeyT, ValueT> {Entries.front().first, &Entries.front().second};
                }
                else if constexpr (size > 64)
                {
                    constexpr auto slots = 4 * std::bit_ceil(size);
                    return detail::SwissMap<KeyT, ValueT, size, slots> {Entries};
                }
                else
                {
                    constexpr auto plan = detail::buildPlan<Entries>();
                    if constexpr (plan.kind == detail::PlanKind::Perfect)
                    {
                        return detail::PerfectMap<KeyT, ValueT, size, plan.slots> {Entries, plan.multiplier};
                    }
                    else
                    {
                        return detail::PointerSwissMap<KeyT, ValueT, size, plan.slots> {Entries};
                    }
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
