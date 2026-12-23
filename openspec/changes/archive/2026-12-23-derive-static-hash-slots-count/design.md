# Design

`PointerSwissMap` теперь имеет template-параметры `(KeyT, ValueT, entrysCount, hashMultiplier, isPerfect)`. `slotsCount` вычисляется внутри класса как `4 * std::bit_ceil(entrysCount)` и используется для типа массива, маски и `hashShiftFor<slotsCount>()`. `BuildPlan` возвращает только `isPerfect` и `hashMultiplier`.

Все прежние проверки сохраняются: `static_assert(slotsCount > entrysCount)`, `std::has_single_bit(slotsCount)`, `static_assert(sizeof таблицы ...)` нет; тесты, которые ранее проверяли `.slotsCount` у `BuildPlan`, удалены, так как ёмкость больше нельзя задать неверно.
