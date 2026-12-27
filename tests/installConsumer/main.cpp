#include <yautils/allocators/arena.hpp>
#include <yautils/allocators/blockAllocator.hpp>
#include <yautils/allocators/blockSource.hpp>
#include <yautils/expected.hpp>
#include <yautils/intrusiveContainers/link.hpp>
#include <yautils/intrusiveContainers/queue.hpp>
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>
#include <yautils/reflect.hpp>
#include <yautils/staticHash/map.hpp>

#include <array>
#include <utility>

struct Payload
{
    int  first {};
    long second {};
};

struct IntrusiveItem : yautils::intrusive::Link<IntrusiveItem>
{
    explicit IntrusiveItem(int initialValue) noexcept : value(initialValue) {}

    int value;
};

struct IntrusivePtrPayload final : yautils::intrusive::RefCounted<IntrusivePtrPayload>
{
    explicit IntrusivePtrPayload(int initialValue) noexcept : value(initialValue) {}

    int value;
};

inline constexpr std::array entries {
    std::pair {1U, 10},
    std::pair {2U, 20},
};
inline constexpr auto table = yautils::staticHash::makeMap<entries>();

static_assert(table.find(1U) != nullptr and *table.find(1U) == 10);
static_assert(yautils::fieldsCount<Payload>() == 2);

int main()
{
    yautils::Expected<int, int> expected(40);
    auto                        mapped = expected.map([](int value) { return value + 2; });
    Payload                     payload {.first = 1, .second = 2};
    yautils::getField<0>(payload) = 42;

    IntrusiveItem                            intrusiveFirst(1);
    IntrusiveItem                            intrusiveSecond(2);
    yautils::intrusive::Queue<IntrusiveItem> queue;
    queue.push(&intrusiveFirst);
    queue.push(&intrusiveSecond);
    const bool containersOk = queue.front() == &intrusiveFirst and queue.back() == &intrusiveSecond and
                              queue.pop() == &intrusiveFirst and queue.front() == &intrusiveSecond;

    auto intrusiveValue = yautils::intrusive::make<IntrusivePtrPayload>(7);
    auto intrusiveCopy  = intrusiveValue;
    intrusiveValue.reset();
    const bool pointerOk =
        intrusiveCopy.get() != nullptr and intrusiveCopy->value == 7 and not static_cast<bool>(intrusiveValue);

    yautils::allocators::BlockAllocator<256, 16, 2> blockSource;
    auto                                            arena        = yautils::allocators::Arena::create(blockSource);
    auto*                                           arenaBytes   = arena ? arena->allocate(16, 16) : nullptr;
    const bool                                      allocatorsOk = arenaBytes != nullptr;

    return mapped.hasValue() and mapped.value() == 42 and payload.first == 42 and containersOk and pointerOk and
                   allocatorsOk
               ? 0
               : 1;
}
