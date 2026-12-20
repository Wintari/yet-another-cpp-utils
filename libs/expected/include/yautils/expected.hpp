#ifndef YautilsExpectedHpp
#define YautilsExpectedHpp

#include <concepts>
#include <exception>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <variant>

namespace yautils
{

struct UnexpectTag
{
    explicit UnexpectTag() = default;
};

inline constexpr UnexpectTag unexpect {};

template <class T, class E>
class Expected;

namespace detail
{
template <class T>
inline constexpr bool isExpected = false;

template <class T, class E>
inline constexpr bool isExpected<Expected<T, E>> = true;

template <class T>
concept ValueObject = std::is_object_v<T> && !std::is_array_v<T>;

template <class R, class From>
concept ExpectedErrorConstructible =
    isExpected<std::remove_cvref_t<R>> && requires { typename std::remove_cvref_t<R>::ErrorType; } &&
    std::constructible_from<typename std::remove_cvref_t<R>::ErrorType, From>;

template <class R, class From>
concept ExpectedValueConstructible =
    isExpected<std::remove_cvref_t<R>> && requires { typename std::remove_cvref_t<R>::ValueType; } &&
    std::constructible_from<typename std::remove_cvref_t<R>::ValueType, From>;
}  // namespace detail

template <class E>
class Unexpected
{
public:
    using ErrorType = E;

    constexpr Unexpected(const Unexpected&) noexcept            = default;
    constexpr Unexpected(Unexpected&&) noexcept                 = default;
    constexpr Unexpected& operator=(const Unexpected&) noexcept = default;
    constexpr Unexpected& operator=(Unexpected&&) noexcept      = default;
    constexpr ~Unexpected()                                     = default;

    template <class G>
    requires std::constructible_from<E, G> && (!std::same_as<std::remove_cvref_t<G>, Unexpected>) &&
             (!std::same_as<std::remove_cvref_t<G>, std::in_place_t>) &&
             (!std::same_as<std::remove_cvref_t<G>, UnexpectTag>)
    constexpr explicit Unexpected(G&& value) noexcept : errorValue(std::forward<G>(value))
    {
    }

    [[nodiscard]] constexpr E&        error() & noexcept { return errorValue; }
    [[nodiscard]] constexpr const E&  error() const& noexcept { return errorValue; }
    [[nodiscard]] constexpr E&&       error() && noexcept { return std::move(errorValue); }
    [[nodiscard]] constexpr const E&& error() const&& noexcept { return std::move(errorValue); }

private:
    E errorValue;
};

template <class E>
Unexpected(E) -> Unexpected<E>;

namespace detail
{
template <class T>
inline constexpr bool isUnexpected = false;

template <class E>
inline constexpr bool isUnexpected<Unexpected<E>> = true;
}  // namespace detail

template <class E>
[[nodiscard]] constexpr Unexpected<std::decay_t<E>> makeUnexpected(E&& error) noexcept
{
    return Unexpected<std::decay_t<E>>(std::forward<E>(error));
}

namespace detail
{
[[noreturn]] inline void terminateContractViolation() noexcept
{
    std::terminate();
}
}  // namespace detail

template <class T, class E>
class Expected
{
    static_assert(!std::is_void_v<T>, "Use Expected<void, E> for void values.");
    static_assert(!std::is_reference_v<T>, "Expected does not store references.");
    static_assert(!std::is_void_v<E>, "The error type must not be void.");
    static_assert(!std::is_reference_v<E>, "The error type must not be a reference.");

public:
    using ValueType = T;
    using ErrorType = E;

    constexpr Expected() noexcept
    requires std::default_initializable<T>
        : storage(std::in_place_index<0>)
    {
    }

    constexpr Expected(const Expected&) noexcept            = default;
    constexpr Expected(Expected&&) noexcept                 = default;
    constexpr Expected& operator=(const Expected&) noexcept = default;
    constexpr Expected& operator=(Expected&&) noexcept      = default;
    ~Expected()                                             = default;

    template <class U>
    requires(!std::same_as<std::remove_cvref_t<U>, Expected>) && (!detail::isExpected<std::remove_cvref_t<U>>) &&
            (!detail::isUnexpected<std::remove_cvref_t<U>>) &&
            (!std::same_as<std::remove_cvref_t<U>, std::in_place_t>) &&
            (!std::same_as<std::remove_cvref_t<U>, UnexpectTag>) && std::constructible_from<T, U>
    constexpr explicit(!std::convertible_to<U, T>) Expected(U&& value) noexcept
        : storage(std::in_place_index<0>, std::forward<U>(value))
    {
    }

    template <class... Args>
    requires std::constructible_from<T, Args...>
    constexpr explicit Expected(std::in_place_t tag, Args&&... args) noexcept
        : storage(std::in_place_index<0>, std::forward<Args>(args)...)
    {
    }

    template <class... Args>
    requires std::constructible_from<E, Args...>
    constexpr explicit Expected(UnexpectTag tag, Args&&... args) noexcept
        : storage(std::in_place_index<1>, std::forward<Args>(args)...)
    {
    }

    template <class G>
    requires std::constructible_from<E, const G&>
    constexpr explicit Expected(const Unexpected<G>& error) noexcept : storage(std::in_place_index<1>, error.error())
    {
    }

    template <class G>
    requires std::constructible_from<E, G>
    constexpr explicit Expected(Unexpected<G>&& error) noexcept
        : storage(std::in_place_index<1>, std::move(error).error())
    {
    }

    [[nodiscard]] constexpr bool     hasValue() const noexcept { return storage.index() == 0; }
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return hasValue(); }

    [[nodiscard]] constexpr T& value() & noexcept
    {
        ensureHasValue();
        return std::get<0>(storage);
    }

    [[nodiscard]] constexpr const T& value() const& noexcept
    {
        ensureHasValue();
        return std::get<0>(storage);
    }

    [[nodiscard]] constexpr T&& value() && noexcept
    {
        ensureHasValue();
        return std::get<0>(std::move(storage));
    }

    [[nodiscard]] constexpr const T&& value() const&& noexcept
    {
        ensureHasValue();
        return std::get<0>(std::move(storage));
    }

    [[nodiscard]] constexpr T&        operator*() & noexcept { return value(); }
    [[nodiscard]] constexpr const T&  operator*() const& noexcept { return value(); }
    [[nodiscard]] constexpr T&&       operator*() && noexcept { return value(); }
    [[nodiscard]] constexpr const T&& operator*() const&& noexcept { return value(); }

    [[nodiscard]] constexpr T*       operator->() noexcept { return std::addressof(value()); }
    [[nodiscard]] constexpr const T* operator->() const noexcept { return std::addressof(value()); }

    [[nodiscard]] constexpr E& error() & noexcept
    {
        ensureHasError();
        return std::get<1>(storage);
    }

    [[nodiscard]] constexpr const E& error() const& noexcept
    {
        ensureHasError();
        return std::get<1>(storage);
    }

    [[nodiscard]] constexpr E&& error() && noexcept
    {
        ensureHasError();
        return std::get<1>(std::move(storage));
    }

    [[nodiscard]] constexpr const E&& error() const&& noexcept
    {
        ensureHasError();
        return std::get<1>(std::move(storage));
    }

    template <class U>
    requires std::copy_constructible<T> && std::convertible_to<U, T>
    [[nodiscard]] constexpr T valueOr(U&& fallback) const& noexcept
    {
        if (hasValue())
        {
            return std::get<0>(storage);
        }
        return std::forward<U>(fallback);
    }

    template <class U>
    requires std::move_constructible<T> && std::convertible_to<U, T>
    [[nodiscard]] constexpr T valueOr(U&& fallback) && noexcept
    {
        if (hasValue())
        {
            return std::get<0>(std::move(storage));
        }
        return std::forward<U>(fallback);
    }

    template <class U>
    requires std::copy_constructible<E> && std::convertible_to<U, E>
    [[nodiscard]] constexpr E errorOr(U&& fallback) const& noexcept
    {
        if (!hasValue())
        {
            return std::get<1>(storage);
        }
        return std::forward<U>(fallback);
    }

    template <class U>
    requires std::move_constructible<E> && std::convertible_to<U, E>
    [[nodiscard]] constexpr E errorOr(U&& fallback) && noexcept
    {
        if (!hasValue())
        {
            return std::get<1>(std::move(storage));
        }
        return std::forward<U>(fallback);
    }

    template <class... Args>
    requires std::constructible_from<T, Args...>
    constexpr T& emplace(Args&&... args) noexcept
    {
        storage.template emplace<0>(std::forward<Args>(args)...);
        return std::get<0>(storage);
    }

    constexpr void swap(Expected& other) noexcept
    requires std::swappable<std::variant<T, E>>
    {
        storage.swap(other.storage);
    }

    friend constexpr void swap(Expected& lhs, Expected& rhs) noexcept
    requires std::swappable<std::variant<T, E>>
    {
        lhs.swap(rhs);
    }

    template <class F>
    requires std::invocable<F, T&> && detail::ValueObject<std::invoke_result_t<F, T&>> && std::constructible_from<E, E&>
    constexpr auto map(F&& f) & noexcept
    {
        using U = std::invoke_result_t<F, T&>;
        if (hasValue())
        {
            return Expected<U, E>(std::invoke(std::forward<F>(f), std::get<0>(storage)));
        }
        return Expected<U, E>(unexpect, std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F, const T&> && detail::ValueObject<std::invoke_result_t<F, const T&>> &&
             std::constructible_from<E, const E&>
    constexpr auto map(F&& f) const& noexcept
    {
        using U = std::invoke_result_t<F, const T&>;
        if (hasValue())
        {
            return Expected<U, E>(std::invoke(std::forward<F>(f), std::get<0>(storage)));
        }
        return Expected<U, E>(unexpect, std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F, T&&> && detail::ValueObject<std::invoke_result_t<F, T&&>> &&
             std::constructible_from<E, E>
    constexpr auto map(F&& f) && noexcept
    {
        using U = std::invoke_result_t<F, T&&>;
        if (hasValue())
        {
            return Expected<U, E>(std::invoke(std::forward<F>(f), std::get<0>(std::move(storage))));
        }
        return Expected<U, E>(unexpect, std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F, const T&&> && detail::ValueObject<std::invoke_result_t<F, const T&&>> &&
             std::constructible_from<E, const E>
    constexpr auto map(F&& f) const&& noexcept
    {
        using U = std::invoke_result_t<F, const T&&>;
        if (hasValue())
        {
            return Expected<U, E>(std::invoke(std::forward<F>(f), std::get<0>(std::move(storage))));
        }
        return Expected<U, E>(unexpect, std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F, E&> && detail::ValueObject<std::invoke_result_t<F, E&>> && std::constructible_from<T, T&>
    constexpr auto mapError(F&& f) & noexcept
    {
        using G = std::invoke_result_t<F, E&>;
        if (hasValue())
        {
            return Expected<T, G>(std::get<0>(storage));
        }
        return Expected<T, G>(unexpect, std::invoke(std::forward<F>(f), std::get<1>(storage)));
    }

    template <class F>
    requires std::invocable<F, const E&> && detail::ValueObject<std::invoke_result_t<F, const E&>> &&
             std::constructible_from<T, const T&>
    constexpr auto mapError(F&& f) const& noexcept
    {
        using G = std::invoke_result_t<F, const E&>;
        if (hasValue())
        {
            return Expected<T, G>(std::get<0>(storage));
        }
        return Expected<T, G>(unexpect, std::invoke(std::forward<F>(f), std::get<1>(storage)));
    }

    template <class F>
    requires std::invocable<F, E&&> && detail::ValueObject<std::invoke_result_t<F, E&&>> &&
             std::constructible_from<T, T>
    constexpr auto mapError(F&& f) && noexcept
    {
        using G = std::invoke_result_t<F, E&&>;
        if (hasValue())
        {
            return Expected<T, G>(std::get<0>(std::move(storage)));
        }
        return Expected<T, G>(unexpect, std::invoke(std::forward<F>(f), std::get<1>(std::move(storage))));
    }

    template <class F>
    requires std::invocable<F, const E&&> && detail::ValueObject<std::invoke_result_t<F, const E&&>> &&
             std::constructible_from<T, const T>
    constexpr auto mapError(F&& f) const&& noexcept
    {
        using G = std::invoke_result_t<F, const E&&>;
        if (hasValue())
        {
            return Expected<T, G>(std::get<0>(std::move(storage)));
        }
        return Expected<T, G>(unexpect, std::invoke(std::forward<F>(f), std::get<1>(std::move(storage))));
    }

    template <class F>
    requires std::invocable<F, T&> && detail::ExpectedErrorConstructible<std::invoke_result_t<F, T&>, E&>
    constexpr auto andThen(F&& f) & noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, T&>>;
        if (hasValue())
        {
            return std::invoke(std::forward<F>(f), std::get<0>(storage));
        }
        return R(unexpect, std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F, const T&> &&
             detail::ExpectedErrorConstructible<std::invoke_result_t<F, const T&>, const E&>
    constexpr auto andThen(F&& f) const& noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, const T&>>;
        if (hasValue())
        {
            return std::invoke(std::forward<F>(f), std::get<0>(storage));
        }
        return R(unexpect, std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F, T&&> && detail::ExpectedErrorConstructible<std::invoke_result_t<F, T&&>, E&&>
    constexpr auto andThen(F&& f) && noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, T&&>>;
        if (hasValue())
        {
            return std::invoke(std::forward<F>(f), std::get<0>(std::move(storage)));
        }
        return R(unexpect, std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F, const T&&> &&
             detail::ExpectedErrorConstructible<std::invoke_result_t<F, const T&&>, const E&&>
    constexpr auto andThen(F&& f) const&& noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, const T&&>>;
        if (hasValue())
        {
            return std::invoke(std::forward<F>(f), std::get<0>(std::move(storage)));
        }
        return R(unexpect, std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F, E&> && detail::ExpectedValueConstructible<std::invoke_result_t<F, E&>, T&>
    constexpr auto orElse(F&& f) & noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, E&>>;
        if (hasValue())
        {
            return R(std::get<0>(storage));
        }
        return std::invoke(std::forward<F>(f), std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F, const E&> &&
             detail::ExpectedValueConstructible<std::invoke_result_t<F, const E&>, const T&>
    constexpr auto orElse(F&& f) const& noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, const E&>>;
        if (hasValue())
        {
            return R(std::get<0>(storage));
        }
        return std::invoke(std::forward<F>(f), std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F, E&&> && detail::ExpectedValueConstructible<std::invoke_result_t<F, E&&>, T&&>
    constexpr auto orElse(F&& f) && noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, E&&>>;
        if (hasValue())
        {
            return R(std::get<0>(std::move(storage)));
        }
        return std::invoke(std::forward<F>(f), std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F, const E&&> &&
             detail::ExpectedValueConstructible<std::invoke_result_t<F, const E&&>, const T&&>
    constexpr auto orElse(F&& f) const&& noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, const E&&>>;
        if (hasValue())
        {
            return R(std::get<0>(std::move(storage)));
        }
        return std::invoke(std::forward<F>(f), std::get<1>(std::move(storage)));
    }

private:
    constexpr void ensureHasValue() const noexcept
    {
        if (!hasValue())
        {
            detail::terminateContractViolation();
        }
    }
    constexpr void ensureHasError() const noexcept
    {
        if (hasValue())
        {
            detail::terminateContractViolation();
        }
    }

    std::variant<T, E> storage;
};

template <class E>
class Expected<void, E>
{
    static_assert(!std::is_void_v<E>, "The error type must not be void.");
    static_assert(!std::is_reference_v<E>, "The error type must not be a reference.");

public:
    using ValueType = void;
    using ErrorType = E;

    constexpr Expected() noexcept : storage(std::in_place_index<0>) {}
    constexpr explicit Expected(std::in_place_t tag) noexcept : storage(std::in_place_index<0>) {}
    constexpr Expected(const Expected&) noexcept            = default;
    constexpr Expected(Expected&&) noexcept                 = default;
    constexpr Expected& operator=(const Expected&) noexcept = default;
    constexpr Expected& operator=(Expected&&) noexcept      = default;
    ~Expected()                                             = default;

    template <class... Args>
    requires std::constructible_from<E, Args...>
    constexpr explicit Expected(UnexpectTag tag, Args&&... args) noexcept
        : storage(std::in_place_index<1>, std::forward<Args>(args)...)
    {
    }

    template <class G>
    requires std::constructible_from<E, const G&>
    constexpr explicit Expected(const Unexpected<G>& error) noexcept : storage(std::in_place_index<1>, error.error())
    {
    }

    template <class G>
    requires std::constructible_from<E, G>
    constexpr explicit Expected(Unexpected<G>&& error) noexcept
        : storage(std::in_place_index<1>, std::move(error).error())
    {
    }

    [[nodiscard]] constexpr bool     hasValue() const noexcept { return storage.index() == 0; }
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return hasValue(); }

    constexpr void value() const noexcept { ensureHasValue(); }

    constexpr void operator*() const noexcept {}

    [[nodiscard]] constexpr E& error() & noexcept
    {
        ensureHasError();
        return std::get<1>(storage);
    }

    [[nodiscard]] constexpr const E& error() const& noexcept
    {
        ensureHasError();
        return std::get<1>(storage);
    }

    [[nodiscard]] constexpr E&& error() && noexcept
    {
        ensureHasError();
        return std::get<1>(std::move(storage));
    }

    [[nodiscard]] constexpr const E&& error() const&& noexcept
    {
        ensureHasError();
        return std::get<1>(std::move(storage));
    }

    constexpr void emplace() noexcept { storage.template emplace<0>(); }
    constexpr void swap(Expected& other) noexcept
    requires std::swappable<std::variant<std::monostate, E>>
    {
        storage.swap(other.storage);
    }

    friend constexpr void swap(Expected& lhs, Expected& rhs) noexcept
    requires std::swappable<std::variant<std::monostate, E>>
    {
        lhs.swap(rhs);
    }

    template <class F>
    requires std::invocable<F> && detail::ValueObject<std::invoke_result_t<F>> && std::constructible_from<E, E&>
    constexpr auto map(F&& f) & noexcept
    {
        using U = std::invoke_result_t<F>;
        if (hasValue())
        {
            return Expected<U, E>(std::invoke(std::forward<F>(f)));
        }
        return Expected<U, E>(unexpect, std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F> && detail::ValueObject<std::invoke_result_t<F>> && std::constructible_from<E, const E&>
    constexpr auto map(F&& f) const& noexcept
    {
        using U = std::invoke_result_t<F>;
        if (hasValue())
        {
            return Expected<U, E>(std::invoke(std::forward<F>(f)));
        }
        return Expected<U, E>(unexpect, std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F> && detail::ValueObject<std::invoke_result_t<F>> && std::constructible_from<E, E>
    constexpr auto map(F&& f) && noexcept
    {
        using U = std::invoke_result_t<F>;
        if (hasValue())
        {
            return Expected<U, E>(std::invoke(std::forward<F>(f)));
        }
        return Expected<U, E>(unexpect, std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F> && detail::ValueObject<std::invoke_result_t<F>> && std::constructible_from<E, const E>
    constexpr auto map(F&& f) const&& noexcept
    {
        using U = std::invoke_result_t<F>;
        if (hasValue())
        {
            return Expected<U, E>(std::invoke(std::forward<F>(f)));
        }
        return Expected<U, E>(unexpect, std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F, E&> && detail::ValueObject<std::invoke_result_t<F, E&>>
    constexpr auto mapError(F&& f) & noexcept
    {
        using G = std::invoke_result_t<F, E&>;
        if (hasValue())
        {
            return Expected<void, G>();
        }
        return Expected<void, G>(unexpect, std::invoke(std::forward<F>(f), std::get<1>(storage)));
    }

    template <class F>
    requires std::invocable<F, const E&> && detail::ValueObject<std::invoke_result_t<F, const E&>>
    constexpr auto mapError(F&& f) const& noexcept
    {
        using G = std::invoke_result_t<F, const E&>;
        if (hasValue())
        {
            return Expected<void, G>();
        }
        return Expected<void, G>(unexpect, std::invoke(std::forward<F>(f), std::get<1>(storage)));
    }

    template <class F>
    requires std::invocable<F, E&&> && detail::ValueObject<std::invoke_result_t<F, E&&>>
    constexpr auto mapError(F&& f) && noexcept
    {
        using G = std::invoke_result_t<F, E&&>;
        if (hasValue())
        {
            return Expected<void, G>();
        }
        return Expected<void, G>(unexpect, std::invoke(std::forward<F>(f), std::get<1>(std::move(storage))));
    }

    template <class F>
    requires std::invocable<F, const E&&> && detail::ValueObject<std::invoke_result_t<F, const E&&>>
    constexpr auto mapError(F&& f) const&& noexcept
    {
        using G = std::invoke_result_t<F, const E&&>;
        if (hasValue())
        {
            return Expected<void, G>();
        }
        return Expected<void, G>(unexpect, std::invoke(std::forward<F>(f), std::get<1>(std::move(storage))));
    }

    template <class F>
    requires std::invocable<F> && detail::ExpectedErrorConstructible<std::invoke_result_t<F>, E&>
    constexpr auto andThen(F&& f) & noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F>>;
        if (hasValue())
        {
            return std::invoke(std::forward<F>(f));
        }
        return R(unexpect, std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F> && detail::ExpectedErrorConstructible<std::invoke_result_t<F>, const E&>
    constexpr auto andThen(F&& f) const& noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F>>;
        if (hasValue())
        {
            return std::invoke(std::forward<F>(f));
        }
        return R(unexpect, std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F> && detail::ExpectedErrorConstructible<std::invoke_result_t<F>, E&&>
    constexpr auto andThen(F&& f) && noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F>>;
        if (hasValue())
        {
            return std::invoke(std::forward<F>(f));
        }
        return R(unexpect, std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F> && detail::ExpectedErrorConstructible<std::invoke_result_t<F>, const E&&>
    constexpr auto andThen(F&& f) const&& noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F>>;
        if (hasValue())
        {
            return std::invoke(std::forward<F>(f));
        }
        return R(unexpect, std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F, E&> && detail::ExpectedErrorConstructible<std::invoke_result_t<F, E&>, E&> &&
             std::default_initializable<std::remove_cvref_t<std::invoke_result_t<F, E&>>>
    constexpr auto orElse(F&& f) & noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, E&>>;
        if (hasValue())
        {
            return R();
        }
        return std::invoke(std::forward<F>(f), std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F, const E&> &&
             detail::ExpectedErrorConstructible<std::invoke_result_t<F, const E&>, const E&> &&
             std::default_initializable<std::remove_cvref_t<std::invoke_result_t<F, const E&>>>
    constexpr auto orElse(F&& f) const& noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, const E&>>;
        if (hasValue())
        {
            return R();
        }
        return std::invoke(std::forward<F>(f), std::get<1>(storage));
    }

    template <class F>
    requires std::invocable<F, E&&> && detail::ExpectedErrorConstructible<std::invoke_result_t<F, E&&>, E&&> &&
             std::default_initializable<std::remove_cvref_t<std::invoke_result_t<F, E&&>>>
    constexpr auto orElse(F&& f) && noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, E&&>>;
        if (hasValue())
        {
            return R();
        }
        return std::invoke(std::forward<F>(f), std::get<1>(std::move(storage)));
    }

    template <class F>
    requires std::invocable<F, const E&&> &&
             detail::ExpectedErrorConstructible<std::invoke_result_t<F, const E&&>, const E&&> &&
             std::default_initializable<std::remove_cvref_t<std::invoke_result_t<F, const E&&>>>
    constexpr auto orElse(F&& f) const&& noexcept
    {
        using R = std::remove_cvref_t<std::invoke_result_t<F, const E&&>>;
        if (hasValue())
        {
            return R();
        }
        return std::invoke(std::forward<F>(f), std::get<1>(std::move(storage)));
    }

private:
    constexpr void ensureHasValue() const noexcept
    {
        if (!hasValue())
        {
            detail::terminateContractViolation();
        }
    }
    constexpr void ensureHasError() const noexcept
    {
        if (hasValue())
        {
            detail::terminateContractViolation();
        }
    }

    std::variant<std::monostate, E> storage;
};

}  // namespace yautils

#endif  // YautilsExpectedHpp
