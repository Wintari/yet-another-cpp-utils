# expected

## Purpose

Типобезопасно представляет результат операции как значение или ошибку и позволяет строить цепочки преобразований в C++20 без исключений.

## ADDED Requirements

### Requirement: Value-or-error representation

`yautils::Expected<ValueT, ErrorT>` MUST hold exactly one of two outcomes: a value of type `ValueT` or an error of type `ErrorT`. It MUST expose `hasValue()` and an explicit `operator bool` that are true only in the value state.

#### Scenario: Constructed from a value

- **WHEN** an `Expected<ValueT, ErrorT>` is constructed from a `ValueT` value
- **THEN** `hasValue()` is true and `operator bool()` is true.

#### Scenario: Constructed from an error

- **WHEN** an `Expected<ValueT, ErrorT>` is constructed from an `Unexpected<ErrorT>`
- **THEN** `hasValue()` is false and `operator bool()` is false.

### Requirement: Checked access to stored outcomes

`Expected<ValueT, ErrorT>` MUST provide `value()`, `error()`, `operator*`, `operator->`, `valueOr()` and `errorOr()`, all noexcept. Calling `value()` on an error MUST violate a precondition and terminate the program without throwing; `error()` and value access require the matching state.

#### Scenario: Value access on success

- **WHEN** `value()`, `operator*` or `operator->` is called on an `Expected` holding `ValueT`
- **THEN** it returns a reference or pointer to that stored value.

#### Scenario: Value access on an error

- **WHEN** `value()` is called on an `Expected<ValueT, ErrorT>` holding `ErrorT`
- **THEN** the program terminates and no exception is thrown.

#### Scenario: Fallback accessors

- **WHEN** `valueOr(fallback)` is called on an error, or `errorOr(fallback)` is called on a value
- **THEN** it returns `fallback`; otherwise it returns a copy or move of the stored outcome.

### Requirement: Unexpected errors and in-place construction

`yautils::Unexpected<ErrorT>` MUST store an `ErrorT`; `makeUnexpected` MUST deduce `ErrorT`. `Expected` MUST support construction from an `Unexpected<ErrorT>` and from `in_place_t`/`UnexpectTag` tags with forwarded arguments and C++20 constraints on the ones that do not convert directly.

#### Scenario: Wrapped error

- **WHEN** an error is wrapped with `Unexpected<ErrorT>` or `makeUnexpected` and passed to `Expected`
- **THEN** the resulting object is in the error state and `error()` equals the wrapped error.

#### Scenario: In-place construction

- **WHEN** `Expected` is constructed with an in-place tag
- **THEN** the chosen outcome is constructed from the forwarded arguments without an extra move.

### Requirement: Void expected specialization

`yautils::Expected<void, ErrorT>` MUST represent success or an error without a stored value: it MUST expose `hasValue()`, `operator bool`, `error()` and `value()` (the latter terminates on error) and MUST support the empty success state and `UnexpectTag` construction.

#### Scenario: Success without a value

- **WHEN** an `Expected<void, ErrorT>` is default-constructed or constructed from an `UnexpectTag` error
- **THEN** `hasValue()` is true or false respectively, and on success `value()` returns without terminating.

#### Scenario: Error in void expected

- **WHEN** `value()` is called on an `Expected<void, ErrorT>` in the error state
- **THEN** the program terminates and no exception is thrown.

### Requirement: Monadic operations

`Expected<ValueT, ErrorT>` MUST provide `map`, `mapError`, `andThen` and `orElse`. Value operations MUST propagate errors unchanged; error operations MUST propagate values unchanged. `andThen`/`orElse` MUST require callbacks that return an `Expected` specialization.

#### Scenario: Mapping a value

- **WHEN** `map(f)` is called on an `Expected` holding a value
- **THEN** it returns an `Expected` carrying `f(value)`; on an error it returns an error with the same `ErrorT`.

#### Scenario: Chaining and recovering

- **WHEN** `andThen(f)` is called on a value or `orElse(f)` on an error
- **THEN** the callback is invoked with the stored outcome and its returned `Expected` is propagated.

#### Scenario: Mapping an error

- **WHEN** `mapError(f)` is called on an error
- **THEN** it returns an `Expected` whose error is `f(error)`; on a value it leaves the value unchanged.

### Requirement: C++20 constraints and value categories

All overloads MUST compile in C++20 with no third-party dependencies. Constructor, mapping and callback participation MUST be constrained with C++20 concepts; invalid types MUST fail overload resolution. Access and monadic operations MUST be available on appropriate `&`, `const&`, `&&` and `const&&` value categories, with moves when called on rvalues.

#### Scenario: Invalid construction excluded

- **WHEN** a type that cannot construct `ValueT` is passed as a value to `Expected<ValueT, ErrorT>`
- **THEN** the value constructor does not participate in overload resolution.

#### Scenario: Move from a temporary

- **WHEN** `value()` or a monadic operation is called on a temporary `Expected`
- **THEN** it moves from the stored outcome instead of copying it.

### Requirement: Exception-free noexcept contract

The library MUST NOT contain throw expressions or let exceptions escape. All public operations and constructors MUST be noexcept, and the library MUST compile with `-fno-exceptions`. Violating a state precondition MUST call `std::terminate`.

#### Scenario: Built without exceptions

- **WHEN** the library tests are compiled with `-fno-exceptions`
- **THEN** compilation and all tests succeed.

#### Scenario: Noexcept API

- **WHEN** code checks `noexcept` on accessors, constructors or monadic operations
- **THEN** the expressions are true.
