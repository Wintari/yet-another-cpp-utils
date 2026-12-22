# Spec Delta

## Purpose

Compile-time неизменяемая map для беззнаковых целочисленных ключей: детерминированный lookup по статически известному набору пар ключ → значение без runtime-инициализации.

## MODIFIED Requirements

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
