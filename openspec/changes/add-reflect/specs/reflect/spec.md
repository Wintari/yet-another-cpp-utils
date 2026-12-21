# Spec Delta

## Purpose

Минимальная compile-time рефлексия агрегата: получить число полей, tuple-представление ссылок на поля, типы полей, доступ по индексу и обход полей без имён, offset и runtime-состояния.

## ADDED Requirements

### Requirement: Field count

`yautils::reflect::fieldsCount<Body>()` SHALL be usable in a constant expression and, for a supported aggregate, SHALL return the number of direct public non-static data members of `Body` as `std::size_t`. The count SHALL reflect the member declaration order basis (index 0 is the first field).

#### Scenario: Aggregate count
- **WHEN** `Body` is a simple aggregate with two data members
- **THEN** `fieldsCount<Body>()` is 2

#### Scenario: Empty aggregate
- **WHEN** `Body` is an empty aggregate
- **THEN** `fieldsCount<Body>()` is 0

### Requirement: Field tuple view

`yautils::reflect::fields(body)` SHALL return a `std::tuple` of references to the direct public non-static data members of `body` in declaration order. It SHALL preserve cv-qualification and value category: an lvalue yields `std::tuple<FieldType&...>`, a const lvalue yields const lvalue references, an rvalue yields rvalue references, and a const rvalue yields const rvalue references. It SHALL be usable in a constant expression and `noexcept`.

#### Scenario: Mutable lvalue tuple view
- **WHEN** a non-const aggregate lvalue is passed to `fields` and an element of the returned tuple is assigned
- **THEN** the corresponding member of the original aggregate has the new value

#### Scenario: Const tuple view
- **WHEN** a const aggregate is passed to `fields`
- **THEN** the tuple element type is a const reference to the field type

#### Scenario: Rvalue tuple view
- **WHEN** an rvalue aggregate is passed to `fields`
- **THEN** the tuple element type is an rvalue reference to the field type and can be moved from

#### Scenario: Empty tuple view
- **WHEN** `body` is an empty aggregate
- **THEN** `fields(body)` returns `std::tuple<>`

### Requirement: Field type and tuple of field types

`yautils::reflect::FieldType<Index, Body>` SHALL name the declared type of the `Index`-th direct data member, with top-level cv/ref removed, for every `0 <= Index < fieldsCount<Body>()`. `yautils::reflect::FieldsTuple<Body>` SHALL name the `std::tuple` of those types in declaration order; its size SHALL equal `fieldsCount<Body>()` and its `Index`-th element SHALL be `FieldType<Index, Body>`. cvref on `Body` SHALL be ignored by both aliases.

#### Scenario: Distinct field types
- **WHEN** `Body` has fields of types `int` and `std::string` in that order
- **THEN** `FieldType<0, Body>` is `int`, `FieldType<1, Body>` is `std::string`, and `FieldsTuple<Body>` is `std::tuple<int, std::string>`

#### Scenario: Same field type repeated
- **WHEN** adjacent fields have the same wrapper type
- **THEN** both corresponding `FieldType` specializations name that wrapper type

### Requirement: Field access by index

`yautils::reflect::getField<Index>(body)` SHALL return a reference to the `Index`-th direct data member and SHALL preserve the cv-qualification and value category of `body`: an lvalue yields a field lvalue, a const lvalue yields a const field lvalue, an rvalue yields a field rvalue, and a const rvalue yields a const field rvalue. It SHALL be equivalent to `std::get<Index>(fields(body))` and `noexcept`.

#### Scenario: Mutating through an lvalue field reference
- **WHEN** a non-const aggregate lvalue is passed to `getField<Index>` and the returned reference is assigned
- **THEN** the corresponding member of the original aggregate has the new value

#### Scenario: Const access
- **WHEN** a const aggregate is passed to `getField<Index>`
- **THEN** the expression type is a const reference to the field type

#### Scenario: Rvalue access
- **WHEN** an rvalue aggregate is passed to `getField<Index>`
- **THEN** the expression type is an rvalue reference to the field type

### Requirement: Field iteration

`yautils::reflect::forEachField(body, visitor)` SHALL be a thin wrapper over `std::apply(std::forward<VisitorT>(visitor), fields(std::forward<BodyT>(body)))`. It SHALL invoke the visitor once with all field references in declaration order, return the visitor's result, preserve cv/ref categories, be usable in a constant expression and be `noexcept`.

#### Scenario: Field references
- **WHEN** `forEachField(body, visitor)` is called with a visitor accepting `(int&, std::string&)`
- **THEN** the visitor receives both fields in declaration order and mutations affect the original aggregate

#### Scenario: Return value
- **WHEN** the visitor returns a value
- **THEN** `forEachField` returns that value

#### Scenario: Empty aggregate
- **WHEN** `forEachField` is invoked for an aggregate with zero fields
- **THEN** the visitor is invoked once with no arguments

### Requirement: Field index iteration

`yautils::reflect::forEachFieldIndex<Body>(visitor)` SHALL invoke the visitor exactly once per field in declaration order, passing `std::integral_constant<std::size_t, Index>` for each index. It SHALL return `void`, be usable in a constant expression and be `noexcept`. The visitor SHALL be taken by value and invoked as an lvalue.

#### Scenario: Compile-time index sequence
- **WHEN** `forEachFieldIndex<Body>` is invoked with a generic lambda that records each index
- **THEN** the recorded indices are `0, 1, ..., fieldsCount<Body>() - 1` in that order

#### Scenario: Empty aggregate
- **WHEN** `forEachFieldIndex` is invoked for an aggregate with zero fields
- **THEN** the visitor is not invoked

### Requirement: Configurable field limit

`yautils::reflect::maxFields` SHALL be a public `inline constexpr std::size_t` configured by the CMake cache option `CPP_UTILS_REFLECT_MAX_FIELDS`, defaulting to 64. The generated field-access overloads SHALL cover `0..maxFields`, and an aggregate with more than `maxFields` fields SHALL be diagnosed at compile time.

#### Scenario: Default limit
- **WHEN** `CPP_UTILS_REFLECT_MAX_FIELDS` is not set
- **THEN** `maxFields` is 64 and an aggregate with 64 fields is supported

#### Scenario: Custom limit
- **WHEN** CMake is configured with `CPP_UTILS_REFLECT_MAX_FIELDS=8`
- **THEN** `maxFields` is 8 and an aggregate with 9 fields is rejected at compile time

### Requirement: Supported aggregates and field limit

A supported aggregate SHALL be a non-union class aggregate with 0..maxFields direct public non-static data members, no base classes, no bit-fields and no direct array or reference fields. The library MUST reject out-of-range field indices and MUST diagnose unsupported shapes exposed by aggregate initialization and structured bindings. A class with no direct data members whose members come only from one base is outside the contract and not guaranteed to be diagnosed.

#### Scenario: Maximum supported field count
- **WHEN** `Body` is a simple aggregate with exactly `maxFields` fields (64 by default)
- **THEN** `fieldsCount<Body>()` is `maxFields`, `getField<maxFields - 1>(body)` accesses the last field, and `forEachField(body, visitor)` passes it to the visitor

#### Scenario: Invalid index
- **WHEN** `getField<Index>` or `FieldType<Index, Body>` is used with `Index >= fieldsCount<Body>()`
- **THEN** the program is ill-formed with a compile-time diagnostic

#### Scenario: More than maxFields fields
- **WHEN** a program uses the reflection interface on an aggregate with more than `maxFields` direct fields
- **THEN** the program is ill-formed with a compile-time diagnostic

#### Scenario: Unsupported aggregate shape
- **WHEN** reflection is used on a union, an aggregate with a base class and its own data members, a non-public data member, a direct array or reference field, or a bit-field
- **THEN** the program is ill-formed with a compile-time diagnostic and no field count is returned

#### Scenario: Unprobeable non-empty aggregate
- **WHEN** an aggregate has data members but its first field cannot be initialized from the probing placeholder type
- **THEN** the program is ill-formed with a compile-time diagnostic and no zero field count is returned

#### Scenario: Base-only limitation
- **WHEN** `Body` is a class with no direct data members whose members come only from a single base class
- **THEN** this shape is outside the supported contract; inherited members may be reflected instead of producing a diagnostic

### Requirement: Compile-time, noexcept and no-RTTI operation

All operations provided by the reflection interface SHALL be `noexcept` and usable in constant expressions. The library MUST compile and be usable with `-fno-exceptions` and `-fno-rtti`, and MUST NOT depend on RTTI, `source_location` or compiler-specific type names.

#### Scenario: Constant evaluation and noexcept
- **WHEN** `fieldsCount`, `fields`, `getField`, `forEachField` and `forEachFieldIndex` are used in `static_assert`/`constexpr` contexts or checked with `noexcept`
- **THEN** they are valid constant expressions and are declared `noexcept`

#### Scenario: No RTTI
- **WHEN** the reflect target and its tests are built with `-fno-exceptions -fno-rtti`
- **THEN** the build and tests succeed without RTTI
