# Design

## Context

После перехода PHF и fallback на pointer-слоты остался отдельный `SwissMap` с `control`-массивом для N > 64. По решению пользователя pointer-Swiss должен использоваться везде вместо control-Swiss.

## Decision

`PointerSwissMap` — единственная Swiss-реализация. Она хранит слот `{KeyT key; const ValueT* value}` (16 байт при 8-байтовых key/value), `nullptr` означает пустой слот; значения остаются в `Entries`. `makeMap` при N > 64 берёт `4 * bit_ceil(N)` слотов и возвращает PointerSwissMap; тот же тип возвращается из fallback-ветки при N ≤ 64. Класс `SwissMap` и массивы `control`/`keys`/`values` удаляются.

## Trade-off

На локальном замере N=1024 control-Swiss был быстрее по miss (примерно 2.0 против 2.5 TSC-тиков) при размере 69 632 против 65 536 байт. Решение использовать pointer-Swiss везде принято осознанно ради единой реализации и меньшего размера таблицы. На N=64 pointer-Swiss примерно паритетен control (в пределах шума), а PHF-путь по-прежнему быстрее обоих.

## Verification

- Compile-time `static_assert(std::is_same_v<...>)`: `map65` и `map1024` теперь `PointerSwissMap`.
- Полный ctest (включая N=1024, zero-key, long-chain и compile-fail) должен остаться зелёным.
- Grep по репозиторию не должен находить `control`-Swiss в коде/README (кроме исторических архивных записей).
