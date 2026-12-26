#include <testSupport.hpp>
#include <yautils/expected.hpp>

#include <concepts>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace
{
using testSupport::check;
using testSupport::failureCount;

struct NoDefault
{
    explicit NoDefault(int value) { (void)value; }
};

struct MoveOnly
{
    int value;
    explicit MoveOnly(int v) : value(v) {}
    MoveOnly(const MoveOnly&)            = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;
    MoveOnly(MoveOnly&&)                 = default;
    MoveOnly& operator=(MoveOnly&&)      = default;
    ~MoveOnly()                          = default;
};

struct Immobile
{
    Immobile() = default;
    explicit Immobile(int value) { (void)value; }
    Immobile(const Immobile&)            = delete;
    Immobile(Immobile&&)                 = delete;
    Immobile& operator=(const Immobile&) = delete;
    Immobile& operator=(Immobile&&)      = delete;
    ~Immobile()                          = default;
};

struct ThrowingDestructor
{
    ThrowingDestructor()                                     = default;
    ThrowingDestructor(const ThrowingDestructor&)            = default;
    ThrowingDestructor(ThrowingDestructor&&)                 = default;
    ThrowingDestructor& operator=(const ThrowingDestructor&) = default;
    ThrowingDestructor& operator=(ThrowingDestructor&&)      = default;
    ~ThrowingDestructor() noexcept(false)                    = default;
};

static_assert(std::convertible_to<int, yautils::Expected<int, std::string>>);
static_assert(not std::constructible_from<yautils::Expected<int, std::string>, std::string>);
static_assert(std::constructible_from<yautils::Expected<int, std::string>, std::in_place_t, int>);
static_assert(std::is_default_constructible_v<yautils::Expected<int, std::string>>);
static_assert(not std::is_default_constructible_v<yautils::Expected<NoDefault, std::string>>);
static_assert(std::is_move_constructible_v<yautils::Expected<MoveOnly, int>>);
static_assert(not std::is_copy_constructible_v<yautils::Expected<MoveOnly, int>>);
static_assert(std::constructible_from<yautils::Expected<int, std::string>, yautils::Unexpected<std::string>>);
static_assert(std::is_nothrow_destructible_v<yautils::Expected<ThrowingDestructor, int>>);
static_assert(std::is_nothrow_destructible_v<yautils::Expected<void, ThrowingDestructor>>);
static_assert(std::is_nothrow_destructible_v<yautils::Unexpected<ThrowingDestructor>>);
template <class ValueT>
concept AcceptsVoidMap = requires(ValueT x) { x.map([](int) {}); };

template <class ValueT>
concept AcceptsPlainAndThen = requires(ValueT x) { x.andThen([](int v) { return v; }); };

static_assert(not AcceptsVoidMap<yautils::Expected<int, std::string>>);

template <class CandidateT>
concept AcceptsMapReturningExpected =
    requires(CandidateT value) { value.map([](int&) { return yautils::Expected<int, std::string>(1); }); };

static_assert(not AcceptsMapReturningExpected<yautils::Expected<int, std::string>>);

template <class CandidateT>
concept AcceptsMapUnexpectTag = requires(CandidateT value) { value.map([](int&) { return yautils::unexpect; }); };

template <class CandidateT>
concept AcceptsMapInPlace = requires(CandidateT value) { value.map([](int&) { return std::in_place; }); };

static_assert(not AcceptsMapUnexpectTag<yautils::Expected<int, std::string>>);
static_assert(not AcceptsMapInPlace<yautils::Expected<int, std::string>>);

using ImmobileExpected = yautils::Expected<Immobile, int>;
ImmobileExpected makeImmobile()
{
    return ImmobileExpected(std::in_place, 42);
}

template <class CandidateT>
concept AcceptsAndThenImmobile = requires(CandidateT value) { value.andThen([](int) { return makeImmobile(); }); };

template <class CandidateT>
concept AcceptsOrElseImmobile = requires(CandidateT value) { value.orElse([](int&) { return makeImmobile(); }); };

static_assert(AcceptsAndThenImmobile<yautils::Expected<int, int>>);
static_assert(AcceptsOrElseImmobile<yautils::Expected<int, int>>);

using ReferenceExpected = yautils::Expected<Immobile, int>;

template <class CandidateT>
concept AcceptsVoidOrElseReference = requires(CandidateT value) {
                                         value.orElse([](int&) -> ReferenceExpected &
                                                                      {
                                                                          static ReferenceExpected expected;
                                                                          return expected;
                                                                      });
                                     };

template <class CandidateT>
concept AcceptsVoidOrElseReferenceConst = requires(const CandidateT& value) {
                                              value.orElse([](const int&) -> ReferenceExpected &
                                                                                 {
                                                                                     static ReferenceExpected expected;
                                                                                     return expected;
                                                                                 });
                                          };

template <class CandidateT>
concept AcceptsVoidOrElseReferenceRvalue =
    requires(CandidateT&& value) {
        std::move(value).orElse([](const int&) -> ReferenceExpected &
                                                      {
                                                          static ReferenceExpected expected;
                                                          return expected;
                                                      });
    };

template <class CandidateT>
concept AcceptsVoidOrElseReferenceConstRvalue =
    requires(const CandidateT&& value) {
        std::move(value).orElse([](const int&) -> ReferenceExpected &
                                                      {
                                                          static ReferenceExpected expected;
                                                          return expected;
                                                      });
    };

static_assert(not AcceptsVoidOrElseReference<yautils::Expected<void, int>>);
static_assert(not AcceptsVoidOrElseReferenceConst<yautils::Expected<void, int>>);
static_assert(not AcceptsVoidOrElseReferenceRvalue<yautils::Expected<void, int>>);
static_assert(not AcceptsVoidOrElseReferenceConstRvalue<yautils::Expected<void, int>>);

using VoidIntExpected    = yautils::Expected<void, int>;
using StringExpected     = yautils::Expected<std::string, int>;
using VoidStringExpected = yautils::Expected<void, std::string>;

template <class CandidateT>
concept AcceptsVoidOrElseNonVoidResult =
    requires(CandidateT&& value) {
        std::forward<CandidateT>(value).orElse([](int) { return StringExpected(std::string("value")); });
    };

template <class CandidateT>
concept AcceptsVoidOrElseVoidResult =
    requires(CandidateT&& value) {
        std::forward<CandidateT>(value).orElse([](int) { return VoidStringExpected(yautils::unexpect, "recovered"); });
    };

static_assert(not AcceptsVoidOrElseNonVoidResult<VoidIntExpected&>);
static_assert(not AcceptsVoidOrElseNonVoidResult<const VoidIntExpected&>);
static_assert(not AcceptsVoidOrElseNonVoidResult<VoidIntExpected>);
static_assert(not AcceptsVoidOrElseNonVoidResult<const VoidIntExpected>);
static_assert(AcceptsVoidOrElseVoidResult<VoidIntExpected&>);
static_assert(AcceptsVoidOrElseVoidResult<const VoidIntExpected&>);
static_assert(AcceptsVoidOrElseVoidResult<VoidIntExpected>);
static_assert(AcceptsVoidOrElseVoidResult<const VoidIntExpected>);
static_assert(not AcceptsPlainAndThen<yautils::Expected<int, std::string>>);
static_assert(requires(yautils::Expected<int, std::string> x) {
                  x.andThen([](int v) { return yautils::Expected<int, std::string>(v); });
              });

static_assert(std::is_nothrow_default_constructible_v<yautils::Expected<int, std::string>>);
static_assert(std::is_nothrow_copy_constructible_v<yautils::Expected<int, std::string>>);
static_assert(std::is_nothrow_move_constructible_v<yautils::Expected<int, std::string>>);
static_assert(std::is_nothrow_copy_assignable_v<yautils::Expected<int, std::string>>);
static_assert(std::is_nothrow_move_assignable_v<yautils::Expected<int, std::string>>);
static_assert(noexcept(std::declval<yautils::Expected<int, std::string>&>().hasValue()));
static_assert(noexcept(std::declval<yautils::Expected<int, std::string>&>().value()));
static_assert(noexcept(std::declval<yautils::Expected<int, std::string>&>().error()));
static_assert(noexcept(std::declval<yautils::Expected<int, std::string>&>().valueOr(0)));
static_assert(noexcept(std::declval<yautils::Expected<int, std::string>&>().emplace(1)));
static_assert(noexcept(std::declval<yautils::Expected<int, std::string>&>().map([](int value) { return value + 1; })));
static_assert(noexcept(std::declval<yautils::Expected<int, std::string>&>().andThen(
    [](int value) { return yautils::Expected<int, std::string>(value); })));
static_assert(noexcept(std::declval<yautils::Expected<void, int>&>().value()));
static_assert(noexcept(std::declval<yautils::Expected<void, int>&>().map([] { return 1; })));
static_assert(std::same_as<decltype(*std::declval<yautils::Expected<int, std::string>&&>()), int&&>);
static_assert(std::same_as<decltype(*std::declval<const yautils::Expected<int, std::string>&&>()), const int&&>);

void testValueState()
{
    yautils::Expected<int, std::string> e(42);
    check(e.hasValue(), "value state hasValue");
    check(static_cast<bool>(e), "value state operator bool");
    check(e.value() == 42, "value() returns the stored value");
    check(*e == 42, "operator* returns the stored value");
    *e = 7;
    check(e.value() == 7, "operator* is writable");
    e.value() = 8;
    check(e.value() == 8, "value() is writable");

    const auto& ce = e;
    check(ce.value() == 8, "const value() works");
    check(*ce == 8, "const operator* works");

    yautils::Expected<std::pair<int, int>, std::string> pair(std::pair<int, int> {3, 4});
    check(pair->first == 3 and pair->second == 4, "operator-> works");

    yautils::Expected<std::string, int> moved(std::string("hello"));
    std::string                         taken = std::move(moved).value();
    check(taken == "hello", "rvalue value() moves the value");

    yautils::Expected<std::string, int> star(std::string("star"));
    std::string                         starValue = *std::move(star);
    check(starValue == "star", "rvalue operator* moves the value");

    const yautils::Expected<std::string, int> constStar(std::string("const star"));
    std::string constStarValue = *static_cast<const yautils::Expected<std::string, int>&&>(constStar);
    check(constStarValue == "const star", "const rvalue operator* works");

    check(e.valueOr(99) == 8, "valueOr returns the stored value");
    check(e.errorOr(std::string("fallback")) == "fallback", "errorOr on a value returns fallback");
}

void testErrorState()
{
    yautils::Expected<int, std::string> e(yautils::unexpect, "bad");
    check(not e.hasValue(), "error state hasValue is false");
    check(not static_cast<bool>(e), "error state operator bool is false");
    check(e.error() == "bad", "error() returns the stored error");
    e.error().push_back(static_cast<char>(33));
    check(e.error() == "bad!", "error() is writable");
    check(e.valueOr(99) == 99, "valueOr on an error returns fallback");

    const auto& ce = e;
    check(ce.error() == "bad!", "const error() works");

    e.emplace(11);
    check(e.hasValue() and e.value() == 11, "emplace changes error to value");
    check(e.errorOr(std::string("fallback")) == "fallback", "errorOr on a value returns fallback");
}

void testUnexpected()
{
    yautils::Unexpected<std::string> error("oops");
    check(error.error() == "oops", "Unexpected stores its error");
    static_assert(std::same_as<decltype(yautils::makeUnexpected(std::string("x"))), yautils::Unexpected<std::string>>);

    auto made = yautils::makeUnexpected(std::string("bad"));
    check(made.error() == "bad", "makeUnexpected stores the error");

    yautils::Expected<int, std::string> e(made);
    check(not e.hasValue() and e.error() == "bad", "Expected can be constructed from Unexpected");

    yautils::Expected<int, std::string> fromRvalue(yautils::Unexpected<std::string> {"rvalue"});
    check(fromRvalue.error() == "rvalue", "Expected can be constructed from Unexpected rvalue");

    yautils::Unexpected<int> number(5);
    number.error() = 6;
    check(number.error() == 6, "Unexpected error() is writable");
}

void testInPlace()
{
    yautils::Expected<std::string, int> value(std::in_place, 3, static_cast<char>(120));
    check(value.hasValue() and value.value() == "xxx", "in_place builds the value");

    yautils::Expected<std::string, int> error(yautils::unexpect, 7);
    check(not error.hasValue() and error.error() == 7, "unexpect builds the error");

    yautils::Expected<int, int> sameType(5);
    yautils::Expected<int, int> sameTypeError(yautils::unexpect, 9);
    check(sameType.value() == 5 and sameTypeError.error() == 9, "ValueT and ErrorT may be the same type");
}

void testVoidSpecialization()
{
    yautils::Expected<void, int> ok;
    check(ok.hasValue(), "default void Expected is a success");
    ok.value();
    yautils::Expected<void, int> okInPlace(std::in_place);
    check(okInPlace.hasValue(), "in_place void Expected is a success");
    okInPlace.emplace();
    check(okInPlace.hasValue(), "emplace keeps void Expected successful");

    yautils::Expected<void, int> error(yautils::unexpect, 9);
    check(not error.hasValue() and error.error() == 9, "void Expected can store an error");

    auto mapped = ok.map([] { return 4; });
    check(mapped.hasValue() and mapped.value() == 4, "void Expected map invokes callback");
    auto mappedError = error.map([] { return 4; });
    check(not mappedError.hasValue() and mappedError.error() == 9, "void Expected map propagates error");

    auto mappedErr = error.mapError([](int value) { return value + 1; });
    check(not mappedErr.hasValue() and mappedErr.error() == 10, "void Expected mapError transforms error");
    auto okErr = ok.mapError([](int value) { return value + 1; });
    check(okErr.hasValue(), "void Expected mapError keeps success");

    auto tagVoidError = error.mapError([](int) { return yautils::unexpect; });
    check(not tagVoidError.hasValue(), "void Expected mapError allows UnexpectTag as the new error type");

    auto chained = ok.andThen([] { return yautils::Expected<int, int>(7); });
    check(chained.hasValue() and chained.value() == 7, "void Expected andThen invokes callback");
    auto chainedError = error.andThen([] { return yautils::Expected<int, int>(1); });
    check(not chainedError.hasValue() and chainedError.error() == 9, "void Expected andThen propagates error");

    auto recovered = error.orElse([](int value) { return yautils::Expected<void, int>(yautils::unexpect, value + 1); });
    check(not recovered.hasValue() and recovered.error() == 10, "void Expected orElse invokes callback on error");
    auto kept = ok.orElse([](int) { return yautils::Expected<void, int>(); });
    check(kept.hasValue(), "void Expected orElse keeps success");

    auto changedError =
        error.orElse([](int) { return yautils::Expected<void, std::string>(yautils::unexpect, "recovered"); });
    check(not changedError.hasValue() and changedError.error() == "recovered",
          "void Expected orElse can change the error type");

    auto changedOnSuccess = ok.orElse([](int) { return yautils::Expected<void, std::string>(yautils::unexpect, "x"); });
    check(changedOnSuccess.hasValue(), "void Expected orElse keeps success for a new error type");
}

void testVoidOrElseEmptySuccess()
{
    int                          calls = 0;
    yautils::Expected<void, int> success;
    auto                         kept = success.orElse(
        [&](int)
        {
            ++calls;
            return yautils::Expected<void, std::string>(yautils::unexpect, "recovered");
        });
    static_assert(std::same_as<decltype(kept), yautils::Expected<void, std::string>>);
    check(calls == 0, "void Expected orElse does not call the callback on success");
    check(kept.hasValue(), "void Expected orElse keeps an empty success");

    yautils::Expected<void, int> failure(yautils::unexpect, 7);
    auto                         recovered = failure.orElse(
        [&](int error)
        {
            ++calls;
            return yautils::Expected<void, std::string>(yautils::unexpect, "recovered:" + std::to_string(error));
        });
    check(calls == 1, "void Expected orElse calls the callback on error");
    check(not recovered.hasValue() and recovered.error() == "recovered:7",
          "void Expected orElse returns the callback result");
}

void testMap()
{
    auto e      = yautils::Expected<int, std::string>(20);
    auto mapped = e.map([](int value) { return value * 2; });
    check(mapped.hasValue() and mapped.value() == 40, "map transforms a value");
    check(e.value() == 20, "map does not consume an lvalue");

    const auto& ce          = e;
    auto        constMapped = ce.map([](int value) { return value + 1; });
    check(constMapped.value() == 21, "map works on const lvalue");

    auto fromRvalue = yautils::Expected<int, std::string>(2).map([](int value) { return value + 1; });
    check(fromRvalue.value() == 3, "map works on rvalue");

    auto error       = yautils::Expected<int, std::string>(yautils::unexpect, "bad");
    auto errorMapped = error.map([](int value) { return value * 2; });
    check(not errorMapped.hasValue() and errorMapped.error() == "bad", "map propagates an error");

    auto moveMapped =
        yautils::Expected<MoveOnly, int>(std::in_place, 4).map([](MoveOnly item) { return item.value * 2; });
    check(moveMapped.value() == 8, "map can move a move-only value");

    static const std::string            referencedText("hello");
    yautils::Expected<std::string, int> text(std::string("hello"));
    auto referenced = text.map([](const std::string&) -> const std::string& { return referencedText; });
    check(referenced.hasValue() and referenced.value() == "hello", "map copies a reference-returning callback result");
}

void testMapError()
{
    auto error  = yautils::Expected<int, std::string>(yautils::unexpect, "bad");
    auto mapped = error.mapError([](const std::string& value) { return value.size(); });
    check(not mapped.hasValue() and mapped.error() == 3, "mapError transforms an error");

    auto value       = yautils::Expected<int, std::string>(20);
    auto valueMapped = value.mapError([](const std::string&) { return std::size_t {0}; });
    check(valueMapped.hasValue() and valueMapped.value() == 20, "mapError propagates a value");

    auto rvalue       = yautils::Expected<int, std::string>(yautils::unexpect, std::string("abc"));
    auto rvalueMapped = std::move(rvalue).mapError([](const std::string& text) { return text.size(); });
    check(not rvalueMapped.hasValue() and rvalueMapped.error() == 3, "mapError works on an rvalue error");

    static const std::string mappedText("mapped error");
    auto referencedError = error.mapError([&](const std::string&) -> const std::string& { return mappedText; });
    check(not referencedError.hasValue() and referencedError.error() == "mapped error",
          "mapError copies a reference-returning callback result");

    auto tagMappedError = error.mapError([](const std::string&) { return yautils::unexpect; });
    static_assert(std::same_as<decltype(tagMappedError)::ErrorType, yautils::UnexpectTag>);
    check(not tagMappedError.hasValue(), "mapError allows UnexpectTag as the new error type");
}

void testAndThen()
{
    auto half = [](int value) -> yautils::Expected<int, std::string>
    {
        if (value % 2 == 0)
        {
            return value / 2;
        }
        return yautils::Expected<int, std::string>(yautils::unexpect, "odd");
    };

    auto even = yautils::Expected<int, std::string>(20).andThen(half);
    check(even.hasValue() and even.value() == 10, "andThen chains a value");
    auto odd = yautils::Expected<int, std::string>(3).andThen(half);
    check(not odd.hasValue() and odd.error() == "odd", "andThen accepts an error from callback");
    auto originalError = yautils::Expected<int, std::string>(yautils::unexpect, "bad").andThen(half);
    check(not originalError.hasValue() and originalError.error() == "bad", "andThen propagates original error");

    const auto& ce         = even;
    auto        constChain = ce.andThen([](int value) { return yautils::Expected<int, std::string>(value + 1); });
    check(constChain.value() == 11, "andThen works on const lvalue");
}

void testOrElse()
{
    auto error = yautils::Expected<int, std::string>(yautils::unexpect, "bad");
    auto recovered =
        error.orElse([](const std::string& text)
                     { return yautils::Expected<int, int>(yautils::unexpect, static_cast<int>(text.size())); });
    check(not recovered.hasValue() and recovered.error() == 3, "orElse can change the error type");

    auto value = yautils::Expected<int, std::string>(20);
    auto kept  = value.orElse([](const std::string&) { return yautils::Expected<int, std::string>(0); });
    check(kept.hasValue() and kept.value() == 20, "orElse keeps a value");

    auto recoveredValue = error.orElse([](const std::string&) { return yautils::Expected<int, std::string>(77); });
    check(recoveredValue.hasValue() and recoveredValue.value() == 77, "orElse can recover");
}

void testSwap()
{
    yautils::Expected<int, std::string> a(1);
    yautils::Expected<int, std::string> b(yautils::unexpect, "error");
    swap(a, b);
    check(not a.hasValue() and a.error() == "error", "swap moves error into a");
    check(b.hasValue() and b.value() == 1, "swap moves value into b");
}

void testWrapperLikeValuePreservation()
{
    using yautils::Expected;
    using yautils::Unexpected;
    using yautils::UnexpectTag;
    using UnexpectedValueExpected = Expected<Unexpected<int>, int>;

    auto makeUnexpectedSuccess = []
    {
        return UnexpectedValueExpected(std::in_place, 5);
    };
    auto checkUnexpectedResult = [](const auto& result)
    {
        check(result.hasValue(), "mapError/orElse keeps the Unexpected value in the success state");
        check(result.hasValue() and result.value().error() == 5, "mapError/orElse preserves the Unexpected value");
    };

    {
        auto source = makeUnexpectedSuccess();
        checkUnexpectedResult(source.mapError([](int) { return 7; }));
        checkUnexpectedResult(source.orElse([](int) { return UnexpectedValueExpected(std::in_place, 11); }));
    }
    {
        const auto source = makeUnexpectedSuccess();
        checkUnexpectedResult(source.mapError([](int) { return 7; }));
        checkUnexpectedResult(source.orElse([](int) { return UnexpectedValueExpected(std::in_place, 11); }));
    }
    {
        checkUnexpectedResult(makeUnexpectedSuccess().mapError([](int) { return 7; }));
        checkUnexpectedResult(
            makeUnexpectedSuccess().orElse([](int) { return UnexpectedValueExpected(std::in_place, 11); }));
    }
    {
        const auto source = makeUnexpectedSuccess();
        checkUnexpectedResult(static_cast<const UnexpectedValueExpected&&>(source).mapError([](int) { return 7; }));
        const auto another = makeUnexpectedSuccess();
        checkUnexpectedResult(static_cast<const UnexpectedValueExpected&&>(another).orElse(
            [](int) { return UnexpectedValueExpected(std::in_place, 11); }));
    }

    {
        Expected<UnexpectTag, int> success(std::in_place);
        auto                       mapped = success.mapError([](int) { return 7; });
        check(mapped.hasValue(), "mapError keeps the UnexpectTag value in the success state");
        auto recovered = success.orElse([](int) { return Expected<UnexpectTag, int>(std::in_place); });
        check(recovered.hasValue(), "orElse keeps the UnexpectTag value in the success state");
    }
    {
        using NestedExpected = Expected<int, int>;
        Expected<NestedExpected, int> success(std::in_place, 5);
        auto                          mapped = success.mapError([](int) { return 7; });
        check(mapped.hasValue() and mapped.value().value() == 5, "mapError keeps the nested Expected value");
        auto recovered = success.orElse([](int) { return Expected<NestedExpected, int>(std::in_place, 9); });
        check(recovered.hasValue() and recovered.value().value() == 5, "orElse keeps the nested Expected value");
    }
}
}  // namespace

int main()
{
    testValueState();
    testErrorState();
    testUnexpected();
    testInPlace();
    testVoidSpecialization();
    testVoidOrElseEmptySuccess();
    testMap();
    testMapError();
    testAndThen();
    testOrElse();
    testSwap();
    testWrapperLikeValuePreservation();
    if (failureCount() != 0)
    {
        std::cerr << failureCount() << " check(s) failed\n";
    }
    return failureCount() == 0 ? 0 : 1;
}
