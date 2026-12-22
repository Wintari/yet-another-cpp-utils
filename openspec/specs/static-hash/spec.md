# static-hash Specification

## Purpose

Compile-time неизменяемая map для беззнаковых целочисленных ключей: детерминированный lookup по статически известному набору пар ключ → значение без runtime-инициализации.

## Requirements

### Requirement: Compile-time map construction

`yautils::staticHash::makeMap<Entries>()` SHALL accept a `std::array<std::pair<KeyT, ValueT>, N>` non-type template parameter and SHALL return an immutable table for those entries. The returned table type SHALL NOT be copy-constructible, move-constructible, copy-assignable or move-assignable. Construction SHALL happen at compile time. The returned table SHALL expose `find(KeyT)` and SHALL be usable in constant expressions and `static_assert`.

#### Scenario: Table in constant evaluation
- **WHEN** `makeMap<entries>()` is assigned to an `inline constexpr auto` variable
- **THEN** its entries can be found with `find` in `static_assert` and in a `constexpr` function

#### Scenario: Empty and singleton tables
- **WHEN** `Entries` has zero or one element
- **THEN** `find` returns the stored pointer for the singleton key and `nullptr` for every other key, while an empty table always returns `nullptr`

#### Scenario: Non-copyable table
- **WHEN** code tries to copy or move a table returned by `makeMap<Entries>()`
- **THEN** the program is ill-formed

### Requirement: Checked lookup

`find(key)` SHALL return a pointer to the stored value when `key` is present and `nullptr` otherwise. It SHALL compare the complete key, SHALL be `noexcept`, and SHALL remain valid for both present and absent keys. Lookup SHALL NOT modify the table and SHALL accept a key by value.

#### Scenario: Present key
- **WHEN** `find` is called with a key from the entries
- **THEN** it returns a pointer to that entry's stored value

#### Scenario: Absent key
- **WHEN** `find` is called with an integer key not present in the entries
- **THEN** it returns `nullptr` even if the hash of the key equals the hash of a present key

### Requirement: Supported keys and values

Keys SHALL be values of unsigned integer types up to 64 bits, excluding `bool`; zero SHALL be accepted as a key. Values SHALL be structural literal types whose default construction, copying and copy assignment are usable in constant expressions. The table SHALL store values by value without changing their content.

#### Scenario: Integer key widths
- **WHEN** `makeMap` is instantiated with distinct supported keys of an unsigned integer type up to 64 bits
- **THEN** lookup succeeds for all keys and returns the original values

#### Scenario: Zero key
- **WHEN** the entries contain the key `0`
- **THEN** `find(0)` returns the stored value and absence of `0` is still reported as `nullptr`

#### Scenario: Unsupported key type
- **WHEN** `makeMap` is instantiated with `bool`, a signed integral, floating-point, pointer or string key
- **THEN** the program is ill-formed with a compile-time diagnostic

### Requirement: Duplicate and limit diagnostics

Repeated keys, unsupported key or value types, and a key count above `maxKeys` SHALL make the program ill-formed with a compile-time diagnostic. A valid set MAY use the full configured limit, including an empty set and a singleton.

#### Scenario: Duplicate keys
- **WHEN** two entries have equal keys
- **THEN** `makeMap` fails to compile with a duplicate-key diagnostic

#### Scenario: Over the configured limit
- **WHEN** N is greater than `maxKeys`
- **THEN** `makeMap` fails to compile with a diagnostic mentioning `maxKeys`

### Requirement: Deterministic construction for valid sets

For every set of N distinct supported keys with N ≤ `maxKeys`, `makeMap<Entries>()` SHALL successfully produce a table. A failed search for a low-capacity fast layout SHALL NOT make the translation ill-formed; construction SHALL fall back to a probing layout that handles any valid set. Lookup SHALL remain correct for both present and absent keys.

#### Scenario: Fast-path budget exhausted
- **WHEN** the limited search for a compact fast layout fails for a valid key set
- **THEN** the table still compiles and all entries remain findable

#### Scenario: Adversarial key set
- **WHEN** a valid key set makes probing chains long
- **THEN** construction still succeeds and lookup remains correct

### Requirement: Configurable maximum

`yautils::staticHash::maxKeys` SHALL be a public `inline constexpr std::size_t` configured by the CMake cache option `CPP_UTILS_STATIC_HASH_MAX_KEYS`, defaulting to 1024. The value SHALL be available to consumers of the `cpp_utils::staticHash` CMake target without generating code.

#### Scenario: Default limit
- **WHEN** `CPP_UTILS_STATIC_HASH_MAX_KEYS` is not set
- **THEN** `maxKeys` is 1024

#### Scenario: Custom limit
- **WHEN** CMake is configured with `CPP_UTILS_STATIC_HASH_MAX_KEYS=64`
- **THEN** `maxKeys` is 64 and a table with 65 keys is rejected at compile time
