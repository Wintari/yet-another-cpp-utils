#ifndef YautilsIntrusiveContainersListHpp
#define YautilsIntrusiveContainersListHpp

#include <cstddef>
#include <exception>
#include <utility>

#include <yautils/intrusiveContainers/link.hpp>

namespace yautils::intrusive
{
template <typename ValueT>
class List
{
public:
    List() noexcept              = default;
    List(const List&)            = delete;
    List& operator=(const List&) = delete;

    List(List&& other) noexcept
        : firstValue(std::exchange(other.firstValue, nullptr))
        , lastValue(std::exchange(other.lastValue, nullptr))
        , elementCount(std::exchange(other.elementCount, std::size_t {0}))
    {
    }

    List& operator=(List&& other) noexcept
    {
        if (this != &other)
        {
            firstValue   = std::exchange(other.firstValue, nullptr);
            lastValue    = std::exchange(other.lastValue, nullptr);
            elementCount = std::exchange(other.elementCount, std::size_t {0});
        }
        return *this;
    }

    ~List() noexcept = default;

    [[nodiscard]] bool        empty() const noexcept { return elementCount == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return elementCount; }

    [[nodiscard]] ValueT*       front() noexcept { return firstValue; }
    [[nodiscard]] const ValueT* front() const noexcept { return firstValue; }
    [[nodiscard]] ValueT*       back() noexcept { return lastValue; }
    [[nodiscard]] const ValueT* back() const noexcept { return lastValue; }

    void pushFront(ValueT* value) noexcept
    {
        details::validateNodeType<ValueT>();
        if (value == nullptr)
        {
            std::terminate();
        }

        auto* link      = static_cast<Link<ValueT>*>(value);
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
        details::validateNodeType<ValueT>();
        if (value == nullptr)
        {
            std::terminate();
        }

        auto* link      = static_cast<Link<ValueT>*>(value);
        link->nextValue = nullptr;
        if (lastValue == nullptr)
        {
            firstValue = value;
        }
        else
        {
            static_cast<Link<ValueT>*>(lastValue)->nextValue = value;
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
        auto* link      = static_cast<Link<ValueT>*>(value);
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
        details::validateNodeType<ValueT>();
        return static_cast<Link<ValueT>*>(value)->nextValue;
    }

    // cppcheck-suppress functionStatic
    [[nodiscard]] const ValueT* nextOf(const ValueT* value) const noexcept
    {
        if (value == nullptr)
        {
            return nullptr;
        }
        details::validateNodeType<ValueT>();
        return static_cast<const Link<ValueT>*>(value)->nextValue;
    }

    void swap(List& other) noexcept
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

}  // namespace yautils::intrusive

#endif
