# Proposal

## Why

`slotsCount` однозначно определяется как `4 * bit_ceil(entrysCount)`. Передавать его как отдельный template-параметр и хранить в `BuildPlan` — лишний дублирующий контракт, который может разойтись с `entrysCount`.

## What Changes

- Убрать `slotsCount` из template-параметров `PointerSwissMap`.
- Вычислять `static constexpr std::size_t slotsCount = 4 * std::bit_ceil(entrysCount);` внутри класса (private).
- Убрать поле `slotsCount` из `BuildPlan` и соответствующие assert-ы тестов; обновить README.

## Capabilities

### New Capabilities

### Modified Capabilities

Нет изменений поведения: только устранение дублирующего template-параметра.

## Impact

`libs/staticHash` header/tests/README; OpenSpec-запись.
