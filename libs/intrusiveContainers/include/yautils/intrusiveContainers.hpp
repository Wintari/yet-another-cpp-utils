#ifndef YautilsIntrusiveContainersHpp
#define YautilsIntrusiveContainersHpp

#include <concepts>
#include <cstddef>
#include <exception>
#include <utility>

namespace yautils
{
template <typename ValueT>
class IntrusiveSinglyListLink;

namespace intrusiveContainersDetail
{
template <typename ValueT>
constexpr void validateNodeType() noexcept
{
    static_assert(std::derived_from<ValueT, IntrusiveSinglyListLink<ValueT>>,
                  "intrusive container nodes must publicly derive from IntrusiveSinglyListLink<ValueT>");
}
}  // namespace intrusiveContainersDetail

template <typename ValueT>
class IntrusiveSinglyListLink
{
public:
    IntrusiveSinglyListLink(const IntrusiveSinglyListLink&)            = delete;
    IntrusiveSinglyListLink& operator=(const IntrusiveSinglyListLink&) = delete;
    IntrusiveSinglyListLink(IntrusiveSinglyListLink&&)                 = delete;
    IntrusiveSinglyListLink& operator=(IntrusiveSinglyListLink&&)      = delete;

protected:
    ~IntrusiveSinglyListLink() noexcept = default;

private:
    friend ValueT;

    template <typename>
    friend class IntrusiveSinglyList;

    IntrusiveSinglyListLink() noexcept = default;

    ValueT* nextValue = nullptr;
};

template <typename ValueT>
class IntrusiveSinglyList
{
public:
    IntrusiveSinglyList() noexcept                             = default;
    IntrusiveSinglyList(const IntrusiveSinglyList&)            = delete;
    IntrusiveSinglyList& operator=(const IntrusiveSinglyList&) = delete;

    IntrusiveSinglyList(IntrusiveSinglyList&& other) noexcept
        : firstValue(std::exchange(other.firstValue, nullptr))
        , lastValue(std::exchange(other.lastValue, nullptr))
        , elementCount(std::exchange(other.elementCount, std::size_t {0}))
    {
    }

    IntrusiveSinglyList& operator=(IntrusiveSinglyList&& other) noexcept
    {
        if (this != &other)
        {
            firstValue   = std::exchange(other.firstValue, nullptr);
            lastValue    = std::exchange(other.lastValue, nullptr);
            elementCount = std::exchange(other.elementCount, std::size_t {0});
        }
        return *this;
    }

    ~IntrusiveSinglyList() noexcept = default;

    [[nodiscard]] bool        empty() const noexcept { return elementCount == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return elementCount; }

    [[nodiscard]] ValueT*       front() noexcept { return firstValue; }
    [[nodiscard]] const ValueT* front() const noexcept { return firstValue; }
    [[nodiscard]] ValueT*       back() noexcept { return lastValue; }
    [[nodiscard]] const ValueT* back() const noexcept { return lastValue; }

    void pushFront(ValueT* value) noexcept
    {
        intrusiveContainersDetail::validateNodeType<ValueT>();
        if (value == nullptr)
        {
            std::terminate();
        }

        auto* link      = static_cast<IntrusiveSinglyListLink<ValueT>*>(value);
        link->nextValue = firstValue;
        firstValue      = value;
        if (lastValue == nullptr)
        {
            lastValue = value;
        }
        ++elementCount;
    }

    void pushBack(ValueT* value) noexcept
    {
        intrusiveContainersDetail::validateNodeType<ValueT>();
        if (value == nullptr)
        {
            std::terminate();
        }

        auto* link      = static_cast<IntrusiveSinglyListLink<ValueT>*>(value);
        link->nextValue = nullptr;
        if (lastValue == nullptr)
        {
            firstValue = value;
        }
        else
        {
            static_cast<IntrusiveSinglyListLink<ValueT>*>(lastValue)->nextValue = value;
        }
        lastValue = value;
        ++elementCount;
    }

    [[nodiscard]] ValueT* popFront() noexcept
    {
        if (firstValue == nullptr)
        {
            return nullptr;
        }

        auto* value     = firstValue;
        auto* link      = static_cast<IntrusiveSinglyListLink<ValueT>*>(value);
        firstValue      = link->nextValue;
        link->nextValue = nullptr;
        --elementCount;
        if (firstValue == nullptr)
        {
            lastValue = nullptr;
        }
        return value;
    }

    // cppcheck-suppress functionStatic
    [[nodiscard]] ValueT* nextOf(ValueT* value) noexcept
    {
        if (value == nullptr)
        {
            return nullptr;
        }
        intrusiveContainersDetail::validateNodeType<ValueT>();
        return static_cast<IntrusiveSinglyListLink<ValueT>*>(value)->nextValue;
    }

    // cppcheck-suppress functionStatic
    [[nodiscard]] const ValueT* nextOf(const ValueT* value) const noexcept
    {
        if (value == nullptr)
        {
            return nullptr;
        }
        intrusiveContainersDetail::validateNodeType<ValueT>();
        return static_cast<const IntrusiveSinglyListLink<ValueT>*>(value)->nextValue;
    }

    void swap(IntrusiveSinglyList& other) noexcept
    {
        std::swap(firstValue, other.firstValue);
        std::swap(lastValue, other.lastValue);
        std::swap(elementCount, other.elementCount);
    }

private:
    ValueT*     firstValue   = nullptr;
    ValueT*     lastValue    = nullptr;
    std::size_t elementCount = 0;
};

template <typename ValueT>
class IntrusiveStack
{
public:
    IntrusiveStack() noexcept                            = default;
    IntrusiveStack(const IntrusiveStack&)                = delete;
    IntrusiveStack& operator=(const IntrusiveStack&)     = delete;
    IntrusiveStack(IntrusiveStack&&) noexcept            = default;
    IntrusiveStack& operator=(IntrusiveStack&&) noexcept = default;
    ~IntrusiveStack() noexcept                           = default;

    void                        push(ValueT* value) noexcept { values.pushFront(value); }
    [[nodiscard]] ValueT*       pop() noexcept { return values.popFront(); }
    [[nodiscard]] ValueT*       top() noexcept { return values.front(); }
    [[nodiscard]] const ValueT* top() const noexcept { return values.front(); }
    [[nodiscard]] bool          empty() const noexcept { return values.empty(); }
    [[nodiscard]] std::size_t   size() const noexcept { return values.size(); }

private:
    IntrusiveSinglyList<ValueT> values {};
};

template <typename ValueT>
class IntrusiveQueue
{
public:
    IntrusiveQueue() noexcept                            = default;
    IntrusiveQueue(const IntrusiveQueue&)                = delete;
    IntrusiveQueue& operator=(const IntrusiveQueue&)     = delete;
    IntrusiveQueue(IntrusiveQueue&&) noexcept            = default;
    IntrusiveQueue& operator=(IntrusiveQueue&&) noexcept = default;
    ~IntrusiveQueue() noexcept                           = default;

    void                        push(ValueT* value) noexcept { values.pushBack(value); }
    [[nodiscard]] ValueT*       pop() noexcept { return values.popFront(); }
    [[nodiscard]] ValueT*       front() noexcept { return values.front(); }
    [[nodiscard]] const ValueT* front() const noexcept { return values.front(); }
    [[nodiscard]] ValueT*       back() noexcept { return values.back(); }
    [[nodiscard]] const ValueT* back() const noexcept { return values.back(); }
    [[nodiscard]] bool          empty() const noexcept { return values.empty(); }
    [[nodiscard]] std::size_t   size() const noexcept { return values.size(); }

private:
    IntrusiveSinglyList<ValueT> values {};
};
}  // namespace yautils

#endif
