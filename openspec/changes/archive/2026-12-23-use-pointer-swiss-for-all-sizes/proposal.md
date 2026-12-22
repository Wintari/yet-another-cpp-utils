# Proposal

## Why

Сейчас `PointerSwissMap` используется только как fallback после исчерпания PHF-бюджета при N ≤ 64, а для N > 64 остался отдельный `SwissMap` с SoA `control`/`keys`/`values`. Решено оставить один Swiss-алгоритм на pointer-слотах для всех размеров и удалить control-реализацию.

## What Changes

- Удалить `detail::SwissMap` с массивами `control`, `keys`, `values`.
- Для N > 64 возвращать `detail::PointerSwissMap<KeyT, ValueT, size, 4 * bit_ceil(size)>`; fallback при N ≤ 64 уже использует его.
- Убрать из README и дизайна разделение «control-Swiss для больших N / pointer-Swiss fallback».
- Добавить compile-time проверки, что таблицы N=65 и N=1024 имеют тип PointerSwissMap.
- Поведение `makeMap`/`find` для пользователя не меняется.

## Capabilities

### New Capabilities

### Modified Capabilities

Нет изменений требований: меняется только внутренняя раскладка.

## Impact

Затрагиваются `libs/staticHash/include/yautils/staticHash.hpp`, тесты, README и эта OpenSpec-запись.
