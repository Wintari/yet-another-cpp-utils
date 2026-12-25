#ifndef YautilsIntrusivePtrPtrHpp
#define YautilsIntrusivePtrPtrHpp

#include <concepts>
#include <cstddef>
#include <exception>
#include <new>
#include <type_traits>
#include <utility>

namespace yautils::intrusive
{
namespace details
{
template <typename ValueT>
concept PtrTarget = requires(ValueT* value) {
                        { value->addRef() } noexcept;
                        { value->release() } noexcept;
                    } and std::is_nothrow_destructible_v<ValueT>;
}  // namespace details

template <typename ValueT>
class Ptr
{
    static_assert(details::PtrTarget<ValueT>,
                  "Ptr requires public noexcept addRef/release and a public noexcept destructor");

public:
    Ptr() noexcept = default;

    explicit Ptr(ValueT* value) noexcept : value(value)
    {
        if (value != nullptr)
        {
            value->addRef();
        }
    }

    explicit Ptr(std::nullptr_t) noexcept {}

    Ptr(const Ptr& other) noexcept : value(other.value)
    {
        if (value != nullptr)
        {
            // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDelete): addRef retains the shared target
            value->addRef();
        }
    }

    Ptr(Ptr&& other) noexcept : value(std::exchange(other.value, nullptr)) {}

    template <typename OtherT>
    requires std::convertible_to<OtherT*, ValueT*>
    // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor)
    Ptr(const Ptr<OtherT>& other) noexcept : value(other.get())
    {
        if (value != nullptr)
        {
            value->addRef();
        }
    }

    template <typename OtherT>
    requires std::convertible_to<OtherT*, ValueT*>
    // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor, cppcoreguidelines-rvalue-reference-param-not-moved)
    Ptr(Ptr<OtherT>&& other) noexcept : value(std::exchange(other.value, nullptr))
    {
    }

    ~Ptr() noexcept { reset(); }

    Ptr& operator=(const Ptr& other) noexcept
    {
        if (this != &other)
        {
            Ptr copy(other);
            swap(copy);
        }
        return *this;
    }

    Ptr& operator=(Ptr&& other) noexcept
    {
        if (this != &other)
        {
            Ptr moved(std::move(other));
            swap(moved);
        }
        return *this;
    }

    template <typename OtherT>
    requires std::convertible_to<OtherT*, ValueT*>
    Ptr& operator=(const Ptr<OtherT>& other) noexcept
    {
        Ptr copy(other);
        swap(copy);
        return *this;
    }

    template <typename OtherT>
    requires std::convertible_to<OtherT*, ValueT*>
    Ptr& operator=(Ptr<OtherT>&& other) noexcept
    {
        Ptr moved(std::move(other));
        swap(moved);
        return *this;
    }

    void reset() noexcept
    {
        if (value != nullptr)
        {
            ValueT* old = std::exchange(value, nullptr);
            old->release();
        }
    }

    [[nodiscard]] ValueT* get() const noexcept { return value; }

    [[nodiscard]] ValueT& operator*() const noexcept
    {
        if (value == nullptr)
        {
            std::terminate();
        }
        return *value;
    }

    [[nodiscard]] ValueT* operator->() const noexcept
    {
        if (value == nullptr)
        {
            std::terminate();
        }
        // NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDelete): operator-> returns a borrowed pointer
        return value;
    }

    [[nodiscard]] explicit operator bool() const noexcept { return value != nullptr; }

    void swap(Ptr& other) noexcept { std::swap(value, other.value); }

private:
    template <typename>
    friend class Ptr;

    ValueT* value = nullptr;
};

template <typename ValueT, typename... ArgumentsT>
requires details::PtrTarget<ValueT> and std::is_nothrow_constructible_v<ValueT, ArgumentsT...>
[[nodiscard]] Ptr<ValueT> make(ArgumentsT&&... arguments) noexcept
{
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
    auto* value = new(std::nothrow) ValueT(std::forward<ArgumentsT>(arguments)...);
    if (value == nullptr)
    {
        return Ptr<ValueT>();
    }
    return Ptr<ValueT>(value);
}
}  // namespace yautils::intrusive

#endif
