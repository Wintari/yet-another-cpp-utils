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

template <class ValueT, class ErrorT>
class Expected;

namespace detail
{
template <class ValueT>
inline constexpr bool isExpected = false;

template <class ValueT, class ErrorT>
inline constexpr bool isExpected<Expected<ValueT, ErrorT>> = true;

template <class ResultT>
concept ExpectedResultConstructible =
    isExpected<std::remove_cvref_t<ResultT>> and
    (not std::is_reference_v<ResultT> or std::constructible_from<std::remove_cvref_t<ResultT>, ResultT>);

template <class ValueT>
concept ValueObject =
    std::is_object_v<std::remove_cvref_t<ValueT>> and not std::is_array_v<std::remove_cvref_t<ValueT>>;

template <class ResultT, class SourceT>
concept ExpectedErrorConstructible =
    ExpectedResultConstructible<ResultT> and requires { typename std::remove_cvref_t<ResultT>::ErrorType; } and
    std::constructible_from<typename std::remove_cvref_t<ResultT>::ErrorType, SourceT>;

template <class ResultT, class SourceT>
concept ExpectedValueConstructible =
    ExpectedResultConstructible<ResultT> and requires { typename std::remove_cvref_t<ResultT>::ValueType; } and
    std::constructible_from<typename std::remove_cvref_t<ResultT>::ValueType, SourceT>;
}  // namespace detail

template <class ErrorT>
class Unexpected
{
public:
    using ErrorType = ErrorT;

    constexpr Unexpected(const Unexpected&) noexcept            = default;
    constexpr Unexpected(Unexpected&&) noexcept                 = default;
    constexpr Unexpected& operator=(const Unexpected&) noexcept = default;
    constexpr Unexpected& operator=(Unexpected&&) noexcept      = default;
    constexpr ~Unexpected()                                     = default;

    template <class OtherErrorT>
    requires std::constructible_from<ErrorT, OtherErrorT> and
             (not std::same_as<std::remove_cvref_t<OtherErrorT>, Unexpected>) and
             (not std::same_as<std::remove_cvref_t<OtherErrorT>, std::in_place_t>) and
             (not std::same_as<std::remove_cvref_t<OtherErrorT>, UnexpectTag>)
    constexpr explicit Unexpected(OtherErrorT&& value) noexcept : errorValue(std::forward<OtherErrorT>(value))
    {
    }

    [[nodiscard]] constexpr ErrorT&        error() & noexcept { return errorValue; }
    [[nodiscard]] constexpr const ErrorT&  error() const& noexcept { return errorValue; }
    [[nodiscard]] constexpr ErrorT&&       error() && noexcept { return std::move(errorValue); }
    [[nodiscard]] constexpr const ErrorT&& error() const&& noexcept { return std::move(errorValue); }

private:
    ErrorT errorValue;
};

template <class ErrorT>
Unexpected(ErrorT) -> Unexpected<ErrorT>;

namespace detail
{
template <class ValueT>
inline constexpr bool isUnexpected = false;

template <class ErrorT>
inline constexpr bool isUnexpected<Unexpected<ErrorT>> = true;

template <class ValueT>
concept MappedValue =
    ValueObject<ValueT> and not isExpected<std::remove_cvref_t<ValueT>> and
    not isUnexpected<std::remove_cvref_t<ValueT>> and not std::same_as<std::remove_cvref_t<ValueT>, UnexpectTag> and
    not std::same_as<std::remove_cvref_t<ValueT>, std::in_place_t> and
    std::constructible_from<std::remove_cvref_t<ValueT>, ValueT>;

template <class ErrorResultT>
concept MappedError =
    ValueObject<ErrorResultT> and std::constructible_from<std::remove_cvref_t<ErrorResultT>, ErrorResultT>;

}  // namespace detail

template <class ErrorT>
[[nodiscard]] constexpr Unexpected<std::decay_t<ErrorT>> makeUnexpected(ErrorT&& error) noexcept
{
    return Unexpected<std::decay_t<ErrorT>>(std::forward<ErrorT>(error));
}

namespace detail
{
[[noreturn]] inline void terminateContractViolation() noexcept
{
    std::terminate();
}
}  // namespace detail

template <class ValueT, class ErrorT>
class Expected
{
    static_assert(not std::is_void_v<ValueT>, "Use Expected<void, ErrorT> for void values.");
    static_assert(not std::is_reference_v<ValueT>, "Expected does not store references.");
    static_assert(not std::is_void_v<ErrorT>, "The error type must not be void.");
    static_assert(not std::is_reference_v<ErrorT>, "The error type must not be a reference.");

public:
    using ValueType = ValueT;
    using ErrorType = ErrorT;

    constexpr Expected() noexcept
    requires std::default_initializable<ValueT>
        : storage(std::in_place_index<0>)
    {
    }

    constexpr Expected(const Expected&) noexcept            = default;
    constexpr Expected(Expected&&) noexcept                 = default;
    constexpr Expected& operator=(const Expected&) noexcept = default;
    constexpr Expected& operator=(Expected&&) noexcept      = default;
    ~Expected()                                             = default;

    template <class OtherValueT>
    requires(not std::same_as<std::remove_cvref_t<OtherValueT>, Expected>) and
            (not detail::isExpected<std::remove_cvref_t<OtherValueT>>) and
            (not detail::isUnexpected<std::remove_cvref_t<OtherValueT>>) and
            (not std::same_as<std::remove_cvref_t<OtherValueT>, std::in_place_t>) and
            (not std::same_as<std::remove_cvref_t<OtherValueT>, UnexpectTag>) and
            std::constructible_from<ValueT, OtherValueT>
    constexpr explicit(not std::convertible_to<OtherValueT, ValueT>) Expected(OtherValueT&& value) noexcept
        : storage(std::in_place_index<0>, std::forward<OtherValueT>(value))
    {
    }

    template <class... Args>
    requires std::constructible_from<ValueT, Args...>
    constexpr explicit Expected(std::in_place_t tag, Args&&... args) noexcept
        : storage(std::in_place_index<0>, std::forward<Args>(args)...)
    {
    }

    template <class... Args>
    requires std::constructible_from<ErrorT, Args...>
    constexpr explicit Expected(UnexpectTag tag, Args&&... args) noexcept
        : storage(std::in_place_index<1>, std::forward<Args>(args)...)
    {
    }

    template <class OtherErrorT>
    requires std::constructible_from<ErrorT, const OtherErrorT&>
    constexpr explicit Expected(const Unexpected<OtherErrorT>& error) noexcept
        : storage(std::in_place_index<1>, error.error())
    {
    }

    template <class OtherErrorT>
    requires std::constructible_from<ErrorT, OtherErrorT>
    constexpr explicit Expected(Unexpected<OtherErrorT>&& error) noexcept
        : storage(std::in_place_index<1>, std::move(error).error())
    {
    }

    [[nodiscard]] constexpr bool     hasValue() const noexcept { return storage.index() == 0; }
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return hasValue(); }

    [[nodiscard]] constexpr ValueT& value() & noexcept
    {
        ensureHasValue();
        return std::get<0>(storage);
    }

    [[nodiscard]] constexpr const ValueT& value() const& noexcept
    {
        ensureHasValue();
        return std::get<0>(storage);
    }

    [[nodiscard]] constexpr ValueT&& value() && noexcept
    {
        ensureHasValue();
        return std::get<0>(std::move(storage));
    }

    [[nodiscard]] constexpr const ValueT&& value() const&& noexcept
    {
        ensureHasValue();
        return std::get<0>(std::move(storage));
    }

    [[nodiscard]] constexpr ValueT&       operator*() & noexcept { return value(); }
    [[nodiscard]] constexpr const ValueT& operator*() const& noexcept { return value(); }
    [[nodiscard]] constexpr ValueT&&      operator*() && noexcept
    {
        ensureHasValue();
        return std::get<0>(std::move(storage));
    }
    [[nodiscard]] constexpr const ValueT&& operator*() const&& noexcept
    {
        ensureHasValue();
        return std::get<0>(std::move(storage));
    }

    [[nodiscard]] constexpr ValueT*       operator->() noexcept { return std::addressof(value()); }
    [[nodiscard]] constexpr const ValueT* operator->() const noexcept { return std::addressof(value()); }

    [[nodiscard]] constexpr ErrorT& error() & noexcept
    {
        ensureHasError();
        return std::get<1>(storage);
    }

    [[nodiscard]] constexpr const ErrorT& error() const& noexcept
    {
        ensureHasError();
        return std::get<1>(storage);
    }

    [[nodiscard]] constexpr ErrorT&& error() && noexcept
    {
        ensureHasError();
        return std::get<1>(std::move(storage));
    }

    [[nodiscard]] constexpr const ErrorT&& error() const&& noexcept
    {
        ensureHasError();
        return std::get<1>(std::move(storage));
    }

    template <class OtherValueT>
    requires std::copy_constructible<ValueT> and std::convertible_to<OtherValueT, ValueT>
    [[nodiscard]] constexpr ValueT valueOr(OtherValueT&& fallback) const& noexcept
    {
        if (hasValue())
        {
            return std::get<0>(storage);
        }
        return std::forward<OtherValueT>(fallback);
    }

    template <class OtherValueT>
    requires std::move_constructible<ValueT> and std::convertible_to<OtherValueT, ValueT>
    [[nodiscard]] constexpr ValueT valueOr(OtherValueT&& fallback) && noexcept
    {
        if (hasValue())
        {
            return std::get<0>(std::move(storage));
        }
        return std::forward<OtherValueT>(fallback);
    }

    template <class OtherErrorT>
    requires std::copy_constructible<ErrorT> and std::convertible_to<OtherErrorT, ErrorT>
    [[nodiscard]] constexpr ErrorT errorOr(OtherErrorT&& fallback) const& noexcept
    {
        if (not hasValue())
        {
            return std::get<1>(storage);
        }
        return std::forward<OtherErrorT>(fallback);
    }

    template <class OtherErrorT>
    requires std::move_constructible<ErrorT> and std::convertible_to<OtherErrorT, ErrorT>
    [[nodiscard]] constexpr ErrorT errorOr(OtherErrorT&& fallback) && noexcept
    {
        if (not hasValue())
        {
            return std::get<1>(std::move(storage));
        }
        return std::forward<OtherErrorT>(fallback);
    }

    template <class... Args>
    requires std::constructible_from<ValueT, Args...>
    constexpr ValueT& emplace(Args&&... args) noexcept
    {
        storage.template emplace<0>(std::forward<Args>(args)...);
        return std::get<0>(storage);
    }

    constexpr void swap(Expected& other) noexcept
    requires std::swappable<std::variant<ValueT, ErrorT>>
    {
        storage.swap(other.storage);
    }

    friend constexpr void swap(Expected& lhs, Expected& rhs) noexcept
    requires std::swappable<std::variant<ValueT, ErrorT>>
    {
        lhs.swap(rhs);
    }

    template <class FuncT>
    requires std::invocable<FuncT, ValueT&> and detail::MappedValue<std::invoke_result_t<FuncT, ValueT&>> and
             std::constructible_from<ErrorT, ErrorT&>
    constexpr auto map(FuncT&& f) & noexcept
    {
        using OtherValueT = std::remove_cvref_t<std::invoke_result_t<FuncT, ValueT&>>;
        if (hasValue())
        {
            return Expected<OtherValueT, ErrorT>(std::invoke(std::forward<FuncT>(f), std::get<0>(storage)));
        }
        return Expected<OtherValueT, ErrorT>(unexpect, std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ValueT&> and
             detail::MappedValue<std::invoke_result_t<FuncT, const ValueT&>> and
             std::constructible_from<ErrorT, const ErrorT&>
    constexpr auto map(FuncT&& f) const& noexcept
    {
        using OtherValueT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ValueT&>>;
        if (hasValue())
        {
            return Expected<OtherValueT, ErrorT>(std::invoke(std::forward<FuncT>(f), std::get<0>(storage)));
        }
        return Expected<OtherValueT, ErrorT>(unexpect, std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ValueT&&> and detail::MappedValue<std::invoke_result_t<FuncT, ValueT&&>> and
             std::constructible_from<ErrorT, ErrorT>
    constexpr auto map(FuncT&& f) && noexcept
    {
        using OtherValueT = std::remove_cvref_t<std::invoke_result_t<FuncT, ValueT&&>>;
        if (hasValue())
        {
            return Expected<OtherValueT, ErrorT>(std::invoke(std::forward<FuncT>(f), std::get<0>(std::move(storage))));
        }
        return Expected<OtherValueT, ErrorT>(unexpect, std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ValueT&&> and
             detail::MappedValue<std::invoke_result_t<FuncT, const ValueT&&>> and
             std::constructible_from<ErrorT, const ErrorT>
    constexpr auto map(FuncT&& f) const&& noexcept
    {
        using OtherValueT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ValueT&&>>;
        if (hasValue())
        {
            return Expected<OtherValueT, ErrorT>(std::invoke(std::forward<FuncT>(f), std::get<0>(std::move(storage))));
        }
        return Expected<OtherValueT, ErrorT>(unexpect, std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ErrorT&> and detail::MappedError<std::invoke_result_t<FuncT, ErrorT&>> and
             std::constructible_from<ValueT, ValueT&>
    constexpr auto mapError(FuncT&& f) & noexcept
    {
        using OtherErrorT = std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&>>;
        if (hasValue())
        {
            return Expected<ValueT, OtherErrorT>(std::get<0>(storage));
        }
        return Expected<ValueT, OtherErrorT>(unexpect, std::invoke(std::forward<FuncT>(f), std::get<1>(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ErrorT&> and
             detail::MappedError<std::invoke_result_t<FuncT, const ErrorT&>> and
             std::constructible_from<ValueT, const ValueT&>
    constexpr auto mapError(FuncT&& f) const& noexcept
    {
        using OtherErrorT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&>>;
        if (hasValue())
        {
            return Expected<ValueT, OtherErrorT>(std::get<0>(storage));
        }
        return Expected<ValueT, OtherErrorT>(unexpect, std::invoke(std::forward<FuncT>(f), std::get<1>(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ErrorT&&> and detail::MappedError<std::invoke_result_t<FuncT, ErrorT&&>> and
             std::constructible_from<ValueT, ValueT>
    constexpr auto mapError(FuncT&& f) && noexcept
    {
        using OtherErrorT = std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&&>>;
        if (hasValue())
        {
            return Expected<ValueT, OtherErrorT>(std::get<0>(std::move(storage)));
        }
        return Expected<ValueT, OtherErrorT>(unexpect,
                                             std::invoke(std::forward<FuncT>(f), std::get<1>(std::move(storage))));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ErrorT&&> and
             detail::MappedError<std::invoke_result_t<FuncT, const ErrorT&&>> and
             std::constructible_from<ValueT, const ValueT>
    constexpr auto mapError(FuncT&& f) const&& noexcept
    {
        using OtherErrorT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&&>>;
        if (hasValue())
        {
            return Expected<ValueT, OtherErrorT>(std::get<0>(std::move(storage)));
        }
        return Expected<ValueT, OtherErrorT>(unexpect,
                                             std::invoke(std::forward<FuncT>(f), std::get<1>(std::move(storage))));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ValueT&> and
             detail::ExpectedErrorConstructible<std::invoke_result_t<FuncT, ValueT&>, ErrorT&>
    constexpr auto andThen(FuncT&& f) & noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, ValueT&>>;
        if (hasValue())
        {
            return std::invoke(std::forward<FuncT>(f), std::get<0>(storage));
        }
        return ResultT(unexpect, std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ValueT&> and
             detail::ExpectedErrorConstructible<std::invoke_result_t<FuncT, const ValueT&>, const ErrorT&>
    constexpr auto andThen(FuncT&& f) const& noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ValueT&>>;
        if (hasValue())
        {
            return std::invoke(std::forward<FuncT>(f), std::get<0>(storage));
        }
        return ResultT(unexpect, std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ValueT&&> and
             detail::ExpectedErrorConstructible<std::invoke_result_t<FuncT, ValueT&&>, ErrorT&&>
    constexpr auto andThen(FuncT&& f) && noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, ValueT&&>>;
        if (hasValue())
        {
            return std::invoke(std::forward<FuncT>(f), std::get<0>(std::move(storage)));
        }
        return ResultT(unexpect, std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ValueT&&> and
             detail::ExpectedErrorConstructible<std::invoke_result_t<FuncT, const ValueT&&>, const ErrorT&&>
    constexpr auto andThen(FuncT&& f) const&& noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ValueT&&>>;
        if (hasValue())
        {
            return std::invoke(std::forward<FuncT>(f), std::get<0>(std::move(storage)));
        }
        return ResultT(unexpect, std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ErrorT&> and
             detail::ExpectedValueConstructible<std::invoke_result_t<FuncT, ErrorT&>, ValueT&>
    constexpr auto orElse(FuncT&& f) & noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&>>;
        if (hasValue())
        {
            return ResultT(std::get<0>(storage));
        }
        return std::invoke(std::forward<FuncT>(f), std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ErrorT&> and
             detail::ExpectedValueConstructible<std::invoke_result_t<FuncT, const ErrorT&>, const ValueT&>
    constexpr auto orElse(FuncT&& f) const& noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&>>;
        if (hasValue())
        {
            return ResultT(std::get<0>(storage));
        }
        return std::invoke(std::forward<FuncT>(f), std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ErrorT&&> and
             detail::ExpectedValueConstructible<std::invoke_result_t<FuncT, ErrorT&&>, ValueT&&>
    constexpr auto orElse(FuncT&& f) && noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&&>>;
        if (hasValue())
        {
            return ResultT(std::get<0>(std::move(storage)));
        }
        return std::invoke(std::forward<FuncT>(f), std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ErrorT&&> and
             detail::ExpectedValueConstructible<std::invoke_result_t<FuncT, const ErrorT&&>, const ValueT&&>
    constexpr auto orElse(FuncT&& f) const&& noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&&>>;
        if (hasValue())
        {
            return ResultT(std::get<0>(std::move(storage)));
        }
        return std::invoke(std::forward<FuncT>(f), std::get<1>(std::move(storage)));
    }

private:
    constexpr void ensureHasValue() const noexcept
    {
        if (not hasValue())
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

    std::variant<ValueT, ErrorT> storage;
};

template <class ErrorT>
class Expected<void, ErrorT>
{
    static_assert(not std::is_void_v<ErrorT>, "The error type must not be void.");
    static_assert(not std::is_reference_v<ErrorT>, "The error type must not be a reference.");

public:
    using ValueType = void;
    using ErrorType = ErrorT;

    constexpr Expected() noexcept : storage(std::in_place_index<0>) {}
    constexpr explicit Expected(std::in_place_t tag) noexcept : storage(std::in_place_index<0>) {}
    constexpr Expected(const Expected&) noexcept            = default;
    constexpr Expected(Expected&&) noexcept                 = default;
    constexpr Expected& operator=(const Expected&) noexcept = default;
    constexpr Expected& operator=(Expected&&) noexcept      = default;
    ~Expected()                                             = default;

    template <class... Args>
    requires std::constructible_from<ErrorT, Args...>
    constexpr explicit Expected(UnexpectTag tag, Args&&... args) noexcept
        : storage(std::in_place_index<1>, std::forward<Args>(args)...)
    {
    }

    template <class OtherErrorT>
    requires std::constructible_from<ErrorT, const OtherErrorT&>
    constexpr explicit Expected(const Unexpected<OtherErrorT>& error) noexcept
        : storage(std::in_place_index<1>, error.error())
    {
    }

    template <class OtherErrorT>
    requires std::constructible_from<ErrorT, OtherErrorT>
    constexpr explicit Expected(Unexpected<OtherErrorT>&& error) noexcept
        : storage(std::in_place_index<1>, std::move(error).error())
    {
    }

    [[nodiscard]] constexpr bool     hasValue() const noexcept { return storage.index() == 0; }
    [[nodiscard]] constexpr explicit operator bool() const noexcept { return hasValue(); }

    constexpr void value() const noexcept { ensureHasValue(); }

    constexpr void operator*() const noexcept { ensureHasValue(); }

    [[nodiscard]] constexpr ErrorT& error() & noexcept
    {
        ensureHasError();
        return std::get<1>(storage);
    }

    [[nodiscard]] constexpr const ErrorT& error() const& noexcept
    {
        ensureHasError();
        return std::get<1>(storage);
    }

    [[nodiscard]] constexpr ErrorT&& error() && noexcept
    {
        ensureHasError();
        return std::get<1>(std::move(storage));
    }

    [[nodiscard]] constexpr const ErrorT&& error() const&& noexcept
    {
        ensureHasError();
        return std::get<1>(std::move(storage));
    }

    constexpr void emplace() noexcept { storage.template emplace<0>(); }
    constexpr void swap(Expected& other) noexcept
    requires std::swappable<std::variant<std::monostate, ErrorT>>
    {
        storage.swap(other.storage);
    }

    friend constexpr void swap(Expected& lhs, Expected& rhs) noexcept
    requires std::swappable<std::variant<std::monostate, ErrorT>>
    {
        lhs.swap(rhs);
    }

    template <class FuncT>
    requires std::invocable<FuncT> and detail::MappedValue<std::invoke_result_t<FuncT>> and
             std::constructible_from<ErrorT, ErrorT&>
    constexpr auto map(FuncT&& f) & noexcept
    {
        using OtherValueT = std::remove_cvref_t<std::invoke_result_t<FuncT>>;
        if (hasValue())
        {
            return Expected<OtherValueT, ErrorT>(std::invoke(std::forward<FuncT>(f)));
        }
        return Expected<OtherValueT, ErrorT>(unexpect, std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT> and detail::MappedValue<std::invoke_result_t<FuncT>> and
             std::constructible_from<ErrorT, const ErrorT&>
    constexpr auto map(FuncT&& f) const& noexcept
    {
        using OtherValueT = std::remove_cvref_t<std::invoke_result_t<FuncT>>;
        if (hasValue())
        {
            return Expected<OtherValueT, ErrorT>(std::invoke(std::forward<FuncT>(f)));
        }
        return Expected<OtherValueT, ErrorT>(unexpect, std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT> and detail::MappedValue<std::invoke_result_t<FuncT>> and
             std::constructible_from<ErrorT, ErrorT>
    constexpr auto map(FuncT&& f) && noexcept
    {
        using OtherValueT = std::remove_cvref_t<std::invoke_result_t<FuncT>>;
        if (hasValue())
        {
            return Expected<OtherValueT, ErrorT>(std::invoke(std::forward<FuncT>(f)));
        }
        return Expected<OtherValueT, ErrorT>(unexpect, std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT> and detail::MappedValue<std::invoke_result_t<FuncT>> and
             std::constructible_from<ErrorT, const ErrorT>
    constexpr auto map(FuncT&& f) const&& noexcept
    {
        using OtherValueT = std::remove_cvref_t<std::invoke_result_t<FuncT>>;
        if (hasValue())
        {
            return Expected<OtherValueT, ErrorT>(std::invoke(std::forward<FuncT>(f)));
        }
        return Expected<OtherValueT, ErrorT>(unexpect, std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ErrorT&> and detail::MappedError<std::invoke_result_t<FuncT, ErrorT&>>
    constexpr auto mapError(FuncT&& f) & noexcept
    {
        using OtherErrorT = std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&>>;
        if (hasValue())
        {
            return Expected<void, OtherErrorT>();
        }
        return Expected<void, OtherErrorT>(unexpect, std::invoke(std::forward<FuncT>(f), std::get<1>(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ErrorT&> and detail::MappedError<std::invoke_result_t<FuncT, const ErrorT&>>
    constexpr auto mapError(FuncT&& f) const& noexcept
    {
        using OtherErrorT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&>>;
        if (hasValue())
        {
            return Expected<void, OtherErrorT>();
        }
        return Expected<void, OtherErrorT>(unexpect, std::invoke(std::forward<FuncT>(f), std::get<1>(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ErrorT&&> and detail::MappedError<std::invoke_result_t<FuncT, ErrorT&&>>
    constexpr auto mapError(FuncT&& f) && noexcept
    {
        using OtherErrorT = std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&&>>;
        if (hasValue())
        {
            return Expected<void, OtherErrorT>();
        }
        return Expected<void, OtherErrorT>(unexpect,
                                           std::invoke(std::forward<FuncT>(f), std::get<1>(std::move(storage))));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ErrorT&&> and detail::MappedError<std::invoke_result_t<FuncT, const ErrorT&&>>
    constexpr auto mapError(FuncT&& f) const&& noexcept
    {
        using OtherErrorT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&&>>;
        if (hasValue())
        {
            return Expected<void, OtherErrorT>();
        }
        return Expected<void, OtherErrorT>(unexpect,
                                           std::invoke(std::forward<FuncT>(f), std::get<1>(std::move(storage))));
    }

    template <class FuncT>
    requires std::invocable<FuncT> and detail::ExpectedErrorConstructible<std::invoke_result_t<FuncT>, ErrorT&>
    constexpr auto andThen(FuncT&& f) & noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT>>;
        if (hasValue())
        {
            return std::invoke(std::forward<FuncT>(f));
        }
        return ResultT(unexpect, std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT> and detail::ExpectedErrorConstructible<std::invoke_result_t<FuncT>, const ErrorT&>
    constexpr auto andThen(FuncT&& f) const& noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT>>;
        if (hasValue())
        {
            return std::invoke(std::forward<FuncT>(f));
        }
        return ResultT(unexpect, std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT> and detail::ExpectedErrorConstructible<std::invoke_result_t<FuncT>, ErrorT&&>
    constexpr auto andThen(FuncT&& f) && noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT>>;
        if (hasValue())
        {
            return std::invoke(std::forward<FuncT>(f));
        }
        return ResultT(unexpect, std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT> and detail::ExpectedErrorConstructible<std::invoke_result_t<FuncT>, const ErrorT&&>
    constexpr auto andThen(FuncT&& f) const&& noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT>>;
        if (hasValue())
        {
            return std::invoke(std::forward<FuncT>(f));
        }
        return ResultT(unexpect, std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ErrorT&> and
             detail::ExpectedResultConstructible<std::invoke_result_t<FuncT, ErrorT&>> and
             std::default_initializable<std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&>>>
    constexpr auto orElse(FuncT&& f) & noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&>>;
        if (hasValue())
        {
            return ResultT();
        }
        return std::invoke(std::forward<FuncT>(f), std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ErrorT&> and
             detail::ExpectedResultConstructible<std::invoke_result_t<FuncT, const ErrorT&>> and
             std::default_initializable<std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&>>>
    constexpr auto orElse(FuncT&& f) const& noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&>>;
        if (hasValue())
        {
            return ResultT();
        }
        return std::invoke(std::forward<FuncT>(f), std::get<1>(storage));
    }

    template <class FuncT>
    requires std::invocable<FuncT, ErrorT&&> and
             detail::ExpectedResultConstructible<std::invoke_result_t<FuncT, ErrorT&&>> and
             std::default_initializable<std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&&>>>
    constexpr auto orElse(FuncT&& f) && noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, ErrorT&&>>;
        if (hasValue())
        {
            return ResultT();
        }
        return std::invoke(std::forward<FuncT>(f), std::get<1>(std::move(storage)));
    }

    template <class FuncT>
    requires std::invocable<FuncT, const ErrorT&&> and
             detail::ExpectedResultConstructible<std::invoke_result_t<FuncT, const ErrorT&&>> and
             std::default_initializable<std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&&>>>
    constexpr auto orElse(FuncT&& f) const&& noexcept
    {
        using ResultT = std::remove_cvref_t<std::invoke_result_t<FuncT, const ErrorT&&>>;
        if (hasValue())
        {
            return ResultT();
        }
        return std::invoke(std::forward<FuncT>(f), std::get<1>(std::move(storage)));
    }

private:
    constexpr void ensureHasValue() const noexcept
    {
        if (not hasValue())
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

    std::variant<std::monostate, ErrorT> storage;
};

}  // namespace yautils

#endif  // YautilsExpectedHpp
