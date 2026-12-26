#include <testSupport.hpp>
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <latch>
#include <new>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
using testSupport::check;
using testSupport::failureCount;

struct ManualTarget
{
    mutable int       references = 0;
    static inline int destroyed  = 0;
    int               value;

    explicit ManualTarget(int initialValue) noexcept : value(initialValue) {}
    ManualTarget(const ManualTarget&)            = delete;
    ManualTarget& operator=(const ManualTarget&) = delete;
    ManualTarget(ManualTarget&&)                 = delete;
    ManualTarget& operator=(ManualTarget&&)      = delete;
    ~ManualTarget() noexcept { ++destroyed; }

    void addRef() const noexcept { ++references; }
    void release() const noexcept
    {
        if (--references == 0)
        {
            delete this;
        }
    }
};

struct Counted final : yautils::intrusive::RefCounted<Counted>
{
    static inline int destroyed = 0;
    int               value;

    explicit Counted(int initialValue) noexcept : value(initialValue) {}
    Counted(const Counted&)            = delete;
    Counted& operator=(const Counted&) = delete;
    Counted(Counted&&)                 = delete;
    Counted& operator=(Counted&&)      = delete;
    ~Counted() noexcept { ++destroyed; }
};

struct PolymorphicBase : yautils::intrusive::RefCounted<PolymorphicBase>
{
    static inline int destroyed = 0;

    PolymorphicBase() noexcept                         = default;
    PolymorphicBase(const PolymorphicBase&)            = delete;
    PolymorphicBase& operator=(const PolymorphicBase&) = delete;
    PolymorphicBase(PolymorphicBase&&)                 = delete;
    PolymorphicBase& operator=(PolymorphicBase&&)      = delete;
    virtual ~PolymorphicBase() noexcept { ++destroyed; }
};

struct PolymorphicDerived final : PolymorphicBase
{
    int value;

    explicit PolymorphicDerived(int initialValue) noexcept : value(initialValue) {}
};

struct CustomValue;

struct CountingDeleter
{
    int* calls     = nullptr;
    int* destroyed = nullptr;

    CountingDeleter() noexcept = default;
    explicit CountingDeleter(int* callsValue, int* destroyedValue) noexcept
        : calls(callsValue)
        , destroyed(destroyedValue)
    {
    }

    CountingDeleter(const CountingDeleter&)            = delete;
    CountingDeleter& operator=(const CountingDeleter&) = delete;
    CountingDeleter(CountingDeleter&& other) noexcept : calls(other.calls), destroyed(other.destroyed)
    {
        other.calls     = nullptr;
        other.destroyed = nullptr;
    }
    CountingDeleter& operator=(CountingDeleter&&) = delete;
    ~CountingDeleter() noexcept
    {
        if (destroyed != nullptr)
        {
            ++*destroyed;
        }
    }

    void operator()(CustomValue* value) const noexcept;
};

struct CustomValue final : yautils::intrusive::RefCounted<CustomValue, CountingDeleter>
{
    static inline int destroyed = 0;
    int               value;

    explicit CustomValue(CountingDeleter deleter, int initialValue) noexcept
        : yautils::intrusive::RefCounted<CustomValue, CountingDeleter>(std::move(deleter))
        , value(initialValue)
    {
    }

    CustomValue(const CustomValue&)            = delete;
    CustomValue& operator=(const CustomValue&) = delete;
    CustomValue(CustomValue&&)                 = delete;
    CustomValue& operator=(CustomValue&&)      = delete;
    ~CustomValue() noexcept { ++destroyed; }
};

void CountingDeleter::operator()(CustomValue* value) const noexcept
{
    delete value;
    check(*destroyed == 0, "custom deleter outlives the object it deletes");
    ++*calls;
}

struct Made final : yautils::intrusive::RefCounted<Made>
{
    static inline int constructions = 0;
    int               first;
    long              second;

    Made(int firstValue, long secondValue) noexcept : first(firstValue), second(secondValue) { ++constructions; }
};

struct ThrowingConstructor final : yautils::intrusive::RefCounted<ThrowingConstructor>
{
    ThrowingConstructor() noexcept(false) { std::terminate(); }
};

struct FailingAllocation final : yautils::intrusive::RefCounted<FailingAllocation>
{
    static void* operator new(std::size_t, const std::nothrow_t&) noexcept { return nullptr; }
};

struct Threaded final : yautils::intrusive::RefCounted<Threaded>
{
    static inline std::atomic<int> destroyed {0};
    Threaded() noexcept                  = default;
    Threaded(const Threaded&)            = delete;
    Threaded& operator=(const Threaded&) = delete;
    Threaded(Threaded&&)                 = delete;
    Threaded& operator=(Threaded&&)      = delete;
    ~Threaded() noexcept { destroyed.fetch_add(1, std::memory_order_relaxed); }
};

static_assert(sizeof(yautils::intrusive::Ptr<ManualTarget>) == sizeof(ManualTarget*));
static_assert(std::is_nothrow_default_constructible_v<yautils::intrusive::Ptr<ManualTarget>>);
static_assert(std::is_nothrow_constructible_v<yautils::intrusive::Ptr<ManualTarget>, ManualTarget*>);
static_assert(std::is_nothrow_copy_constructible_v<yautils::intrusive::Ptr<ManualTarget>>);
static_assert(std::is_nothrow_move_constructible_v<yautils::intrusive::Ptr<ManualTarget>>);
static_assert(std::is_nothrow_copy_assignable_v<yautils::intrusive::Ptr<ManualTarget>>);
static_assert(std::is_nothrow_move_assignable_v<yautils::intrusive::Ptr<ManualTarget>>);
static_assert(std::is_nothrow_destructible_v<yautils::intrusive::Ptr<ManualTarget>>);
static_assert(noexcept(std::declval<yautils::intrusive::Ptr<ManualTarget>&>().reset()));
static_assert(noexcept(std::declval<yautils::intrusive::Ptr<ManualTarget>&>().swap(
    std::declval<yautils::intrusive::Ptr<ManualTarget>&>())));
static_assert(not std::is_copy_constructible_v<Counted>);
static_assert(not std::is_move_constructible_v<Counted>);
static_assert(not std::is_copy_assignable_v<Counted>);
static_assert(not std::is_move_assignable_v<Counted>);
static_assert(not std::is_nothrow_constructible_v<ThrowingConstructor>);
static_assert(
    std::is_convertible_v<yautils::intrusive::Ptr<PolymorphicDerived>, yautils::intrusive::Ptr<PolymorphicBase>>);
static_assert(
    not std::is_convertible_v<yautils::intrusive::Ptr<PolymorphicBase>, yautils::intrusive::Ptr<PolymorphicDerived>>);

void testEmptyPointer()
{
    yautils::intrusive::Ptr<ManualTarget> empty;
    check(empty.get() == nullptr, "default Ptr is empty");
    check(not static_cast<bool>(empty), "default Ptr bool is false");
    empty.reset();

    yautils::intrusive::Ptr<ManualTarget> fromNull(nullptr);
    check(fromNull.get() == nullptr and not static_cast<bool>(fromNull), "Ptr(nullptr) is empty");
}

void testRawPointerAndCopy()
{
    ManualTarget::destroyed = 0;
    auto* raw               = new ManualTarget(7);
    check(raw->references == 0, "target starts with zero references");

    {
        yautils::intrusive::Ptr<ManualTarget> first(raw);
        check(raw->references == 1, "raw pointer adds one reference");
        check(first.get() == raw and static_cast<bool>(first), "raw pointer is owned");
        check(first->value == 7 and (*first).value == 7, "pointer-like access reaches the target");

        yautils::intrusive::Ptr<ManualTarget> second(first);
        check(raw->references == 2, "copy adds one reference");
        first.reset();
        check(raw->references == 1, "reset releases one reference");
        check(second.get() == raw and second->value == 7, "copy keeps the target alive");
        second.reset();
    }
    check(ManualTarget::destroyed == 1, "last release destroys the target exactly once");
}

void testCopyAssignmentAndSelfAssignment()
{
    ManualTarget::destroyed = 0;
    yautils::intrusive::Ptr<ManualTarget> first(new ManualTarget(1));
    yautils::intrusive::Ptr<ManualTarget> second(new ManualTarget(2));
    const auto*                           firstRaw = first.get();

    second = first;
    check(second.get() == firstRaw and firstRaw->references == 2, "copy assignment retains the source target");
    check(ManualTarget::destroyed == 1, "copy assignment releases the old target");
    first.reset();
    check(firstRaw->references == 1, "remaining copy still owns the target");
    second.reset();
    check(ManualTarget::destroyed == 2, "all targets are destroyed once");

    yautils::intrusive::Ptr<ManualTarget> self(new ManualTarget(3));
    const auto*                           selfRaw = self.get();
    self                                          = self;
    check(self.get() == selfRaw and selfRaw->references == 1,
          "self-copy assignment leaves pointer and count unchanged");
    self.reset();
    check(ManualTarget::destroyed == 3, "self-assigned target is destroyed once");
}

void testMoveAndSwap()
{
    ManualTarget::destroyed                   = 0;
    auto*                                 raw = new ManualTarget(11);
    yautils::intrusive::Ptr<ManualTarget> source(raw);

    yautils::intrusive::Ptr<ManualTarget> moved(std::move(source));
    // NOLINTNEXTLINE(bugprone-use-after-move, clang-analyzer-cplusplus.Move): moved-from state is under test
    check(source.get() == nullptr and
              not static_cast<bool>(source),  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move)
          "move construction empties the source");
    check(moved.get() == raw and raw->references == 1, "move construction transfers the reference unchanged");

    yautils::intrusive::Ptr<ManualTarget> assigned;
    assigned = std::move(moved);
    check(moved.get() == nullptr,  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move)
          "move assignment empties the source");
    check(assigned.get() == raw and raw->references == 1, "move assignment transfers the reference unchanged");
    assigned = std::move(assigned);
    check(assigned.get() == raw and raw->references == 1, "self-move assignment is harmless");

    yautils::intrusive::Ptr<ManualTarget> first(new ManualTarget(12));
    yautils::intrusive::Ptr<ManualTarget> second(new ManualTarget(13));
    const auto*                           firstRaw = first.get();
    second                                         = std::move(first);
    check(second.get() == firstRaw and
              firstRaw->references == 1 and  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move)
              // NOLINTNEXTLINE(bugprone-use-after-move, clang-analyzer-cplusplus.Move): moved-from state is under test
              first.get() == nullptr,
          "move assignment handles a non-empty destination");
    check(ManualTarget::destroyed == 1, "move assignment releases the old destination exactly once");

    yautils::intrusive::Ptr<ManualTarget> other(new ManualTarget(14));
    const auto*                           assignedRaw = assigned.get();
    const auto*                           otherRaw    = other.get();
    assigned.swap(other);
    check(assigned.get() == otherRaw and other.get() == assignedRaw, "swap exchanges pointers");
    check(assignedRaw->references == 1 and otherRaw->references == 1, "swap does not change reference counts");

    assigned.reset();
    other.reset();
    second.reset();
    check(ManualTarget::destroyed == 4, "moved and swapped targets are destroyed once");
}

void testRefCounted()
{
    Counted::destroyed = 0;
    yautils::intrusive::Ptr<Counted> first(new Counted(9));
    yautils::intrusive::Ptr<Counted> second(first);
    first.reset();
    check(Counted::destroyed == 0 and second->value == 9, "RefCounted object stays alive while one copy remains");
    second.reset();
    check(Counted::destroyed == 1, "final RefCounted release deletes the derived object once");
}

void testCustomDeleter()
{
    CustomValue::destroyed = 0;
    int calls              = 0;
    int deleterDestroyed   = 0;
    {
        yautils::intrusive::Ptr<CustomValue> value(new CustomValue(CountingDeleter {&calls, &deleterDestroyed}, 42));
        yautils::intrusive::Ptr<CustomValue> copy = value;
        value.reset();
        check(calls == 0, "custom deleter is not called while a reference remains");
        copy.reset();
        check(calls == 1, "custom deleter is called once on the final release");
        check(CustomValue::destroyed == 1, "custom deleter destroys the object once");
        check(deleterDestroyed == 1, "custom deleter itself lives until its call returns");
    }
}

void testInheritanceConversion()
{
    PolymorphicBase::destroyed = 0;
    {
        yautils::intrusive::Ptr<PolymorphicDerived> derived(new PolymorphicDerived(7));
        yautils::intrusive::Ptr<PolymorphicBase>    base = derived;
        check(base.get() != nullptr, "converted pointer owns the base subobject");
        derived.reset();
        check(PolymorphicBase::destroyed == 0, "converting copy keeps the derived object alive");
        base.reset();
        check(PolymorphicBase::destroyed == 1, "virtual destructor destroys the derived object through the base");
    }
    {
        yautils::intrusive::Ptr<PolymorphicDerived> derived(new PolymorphicDerived(8));
        yautils::intrusive::Ptr<PolymorphicBase>    base(std::move(derived));
        check(derived.get() == nullptr,  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move)
              "converting move empties the source");
        base.reset();
        check(PolymorphicBase::destroyed == 2, "converting move preserves unique ownership");
    }
    {
        yautils::intrusive::Ptr<PolymorphicDerived> derived(new PolymorphicDerived(9));
        yautils::intrusive::Ptr<PolymorphicBase>    base(new PolymorphicBase);
        base = derived;
        check(PolymorphicBase::destroyed == 3, "converting copy assignment releases the old destination");
        check(base.get() != nullptr, "converting copy assignment acquires the base subobject");
        base = derived;
        check(PolymorphicBase::destroyed == 3, "converting copy assignment handles an alias target");
        derived.reset();
        check(PolymorphicBase::destroyed == 3, "converting copy assignment retains ownership");
        base.reset();
        check(PolymorphicBase::destroyed == 4, "converted target is destroyed once");
    }
    {
        yautils::intrusive::Ptr<PolymorphicDerived> derived(new PolymorphicDerived(10));
        yautils::intrusive::Ptr<PolymorphicBase>    base(new PolymorphicBase);
        base = std::move(derived);
        check(PolymorphicBase::destroyed == 5, "converting move assignment releases the old destination");
        // NOLINTNEXTLINE(bugprone-use-after-move, clang-analyzer-cplusplus.Move): moved-from state is under test
        check(derived.get() == nullptr and
                  base.get() != nullptr,  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move)
              "converting move assignment transfers ownership");
        base.reset();
        check(PolymorphicBase::destroyed == 6, "converting move-assigned target is destroyed once");
    }
}

void testMake()
{
    Made::constructions = 0;
    auto made           = yautils::intrusive::make<Made>(13, 21L);
    check(made.get() != nullptr and made->first == 13 and made->second == 21L, "make forwards constructor arguments");
    check(Made::constructions == 1, "make constructs the object exactly once");
    auto copy = made;
    made.reset();
    check(copy->first == 13,  // NOLINT(clang-analyzer-cplusplus.NewDelete): copy keeps the object alive
          "make returns an owning pointer");

    auto failed = yautils::intrusive::make<FailingAllocation>();
    check(failed.get() == nullptr and not static_cast<bool>(failed), "failed allocation returns an empty pointer");
}

void testThreadSafety()
{
    Threaded::destroyed.store(0, std::memory_order_relaxed);
    yautils::intrusive::Ptr<Threaded> original(new Threaded);
    constexpr int                     threadCount = 8;
    std::latch                        ready(threadCount);
    std::latch                        start(1);

    std::vector<std::thread> threads;
    threads.reserve(threadCount);
    for (int threadIndex = 0; threadIndex < threadCount; ++threadIndex)
    {
        threads.emplace_back(
            [&ready, &start, &original]
            {
                yautils::intrusive::Ptr<Threaded> copy(original);
                ready.count_down();
                start.wait();
                copy.reset();
            });
    }
    ready.wait();
    original.reset();
    start.count_down();
    for (auto& thread : threads)
    {
        thread.join();
    }
    check(Threaded::destroyed.load(std::memory_order_relaxed) == 1,
          "concurrent copies destroy the object exactly once in a worker thread");
}
}  // namespace

int main(int argc, char** argv)
{
    if (argc == 2)
    {
        const std::string_view mode(argv[1]);
        if (mode == "--expect-terminate-deref" or mode == "--expect-terminate-arrow")
        {
            std::set_terminate([]() noexcept { std::_Exit(0); });
            yautils::intrusive::Ptr<ManualTarget> empty;
            if (mode == "--expect-terminate-arrow")
            {
                static_cast<void>(empty.operator->());
            }
            else
            {
                static_cast<void>(*empty);
            }
            return 1;
        }
    }

    testEmptyPointer();
    testRawPointerAndCopy();
    testCopyAssignmentAndSelfAssignment();
    testMoveAndSwap();
    testRefCounted();
    testCustomDeleter();
    testInheritanceConversion();
    testMake();
    testThreadSafety();

    if (failureCount() != 0)
    {
        std::cerr << failureCount() << " failure(s)\n";
        return 1;
    }
    return 0;
}
