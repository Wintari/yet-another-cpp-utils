# Spec Delta

## MODIFIED Requirements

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
