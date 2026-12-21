# Spec Delta

## Purpose

Минимальная compile-time рефлексия агрегата: получить количество полей, тип поля, ссылку на поле по индексу и обойти поля по индексам без имён, offset и runtime-состояния.

## ADDED Requirements

### Requirement: Field count

`yautils::reflect::fieldCount<Body>()` SHALL be usable in a constant expression and, for a supported aggregate, SHALL return the number of direct public non-static data members of `Body` as `std::size_t`. The count SHALL reflect the member declaration order basis (index 0 is the first field).

#### Scenario: Aggregate count
- **WHEN** `Body` is a simple aggregate with two data members
- **THEN** `fieldCount<Body>()` is 2

#### Scenario: Empty aggregate
- **WHEN** `Body` is an empty aggregate
- **THEN** `fieldCount<Body>()` is 0

### Requirement: Field type by index

`yautils::reflect::FieldType<Index, Body>` SHALL name the declared type of the `Index`-th direct data member, with top-level cv/ref removed, for every `0 <= Index < fieldCount<Body>()`.

#### Scenario: Distinct field types
- **WHEN** `Body` has fields of types `int` and `std::string` in that order
- **THEN** `FieldType<0, Body>` is `int` and `FieldType<1, Body>` is `std::string`

#### Scenario: Same field type repeated
- **WHEN** adjacent fields have the same wrapper type
- **THEN** both corresponding `FieldType` specializations name that wrapper type

### Requirement: Field access by index

`yautils::reflect::get<Index>(body)` SHALL return a reference to the `Index`-th direct data member and SHALL preserve the cv-qualification and value category of `body`: an lvalue yields a field lvalue, a const lvalue yields a const field lvalue, an rvalue yields a field rvalue, and a const rvalue yields a const field rvalue.

#### Scenario: Mutating through an lvalue field reference
- **WHEN** a non-const aggregate lvalue is passed to `get<Index>` and the returned reference is assigned
- **THEN** the corresponding member of the original aggregate has the new value

#### Scenario: Const access
- **WHEN** a const aggregate is passed to `get<Index>`
- **THEN** the expression type is a const reference to the field type

#### Scenario: Rvalue access
- **WHEN** an rvalue aggregate is passed to `get<Index>`
- **THEN** the expression type is an rvalue reference to the field type

### Requirement: Field iteration

`yautils::reflect::forEachField<Body>(visitor)` SHALL invoke `visitor` exactly once for every field, in declaration order, passing `std::integral_constant<std::size_t, Index>` for each index. The function SHALL be usable in a constant expression and SHALL return `void`.

#### Scenario: Compile-time index sequence
- **WHEN** `forEachField<Body>` is invoked with a generic lambda that records each `Index` in a constexpr array
- **THEN** the recorded indices are `0, 1, ..., fieldCount<Body>() - 1` in that order

#### Scenario: Empty aggregate
- **WHEN** `forEachField` is invoked for an aggregate with zero fields
- **THEN** the visitor is not invoked

### Requirement: Supported aggregates and field limit

A supported aggregate SHALL be a non-union class aggregate with 0..64 direct public non-static data members, no base classes, no bit-fields and no direct array or reference fields. The library MUST reject out-of-range field indices and MUST diagnose unsupported shapes exposed by aggregate initialization and structured bindings. A class with no direct data members whose members come only from one base is outside the contract and not guaranteed to be diagnosed.

#### Scenario: Maximum supported field count
- **WHEN** `Body` is a simple aggregate with exactly 64 fields
- **THEN** `fieldCount<Body>()` is 64 and `get<63>(body)` and `forEachField<Body>` operate on the last field

#### Scenario: Invalid index
- **WHEN** `get<Index>` or `FieldType<Index, Body>` is used with `Index >= fieldCount<Body>()`
- **THEN** the program is ill-formed with a compile-time diagnostic

#### Scenario: More than 64 fields
- **WHEN** a program uses the reflection interface on an aggregate with more than 64 direct fields
- **THEN** the program is ill-formed with a compile-time diagnostic

#### Scenario: Unsupported aggregate shape
- **WHEN** reflection is used on a union, an aggregate with a base class and its own data members, a non-public data member, a direct array or reference field, or a bit-field
- **THEN** the program is ill-formed with a compile-time diagnostic and no field count is returned

#### Scenario: Base-only limitation
- **WHEN** `Body` is a class with no direct data members whose members come only from a single base class
- **THEN** this shape is outside the supported contract; inherited members may be reflected instead of producing a diagnostic

### Requirement: Compile-time, noexcept and no-RTTI operation

All operations provided by the reflection interface SHALL be `noexcept` and usable in constant expressions. The library MUST compile and be usable with `-fno-exceptions` and `-fno-rtti`, and MUST NOT depend on RTTI, `source_location` or compiler-specific type names.

#### Scenario: Constant evaluation and noexcept
- **WHEN** `fieldCount`, `get` and `forEachField` are used in `static_assert`/`constexpr` contexts or checked with `noexcept`
- **THEN** they are valid constant expressions and are declared `noexcept`

#### Scenario: No RTTI
- **WHEN** the reflect target and its tests are built with `-fno-exceptions -fno-rtti`
- **THEN** the build and tests succeed without RTTI
