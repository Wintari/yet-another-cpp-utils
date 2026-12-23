# Proposal

## Why

Сейчас PHF и pointer-Swiss представлены двумя классами; поиск перебирает уровни B/2B/4B с бюджетами, для которых требовался `-fconstexpr-steps=8000000`, а для N > 64 поиск вообще не запускался. По результатам VTune и обсуждения фиксируем единый pointer-Swiss класс, всегда ёмкость `4 * bitceil(N)`, поиск множителя по средней длине успешного пробирования и бюджет, укладывающийся в дефолтный лимит Clang 1 048 576 шагов.

## What Changes

- Один `PointerSwissMap<KeyT, ValueT, entrysCount, slotsCount, hashMultiplier, isPerfect>` с приватными слотами и обычным `find`; `makeMap` возвращает сам объект map.
- `slotsCount = 4 * bitceil(N)`, `hashShift` вычисляется из `slotsCount`; `hashMultiplier` — template-константа.
- `buildPlan` перебирает множители `splitMix64(attempt * golden + 77) | 1`; для каждой попытки считает сумму длин линейного пробирования; при perfect останавливается, иначе берёт лучший по средней длине.
- Бюджеты (avg-probe, без cap): 2→16384, 4→8192, 8→8192, 16→4096, 32→2048, 64→1024, 128→512, 256→256, 512→128, 1024→64; для `bitceil>1024` поиск отключён.
- Удалён `-fconstexpr-steps=8000000` из CMake; дубликаты ключей проверяются сортировкой (O(N log N)), чтобы N=1024 укладывался в 1M шагов.
- Тесты и README обновлены: `isPerfect`, `slotsCount`, `hashMultiplier`, naming `entrysCount/hashMultiplier/slotsCount/hashShift`; фикстуры под новые бюджеты.

## Capabilities

### New Capabilities

### Modified Capabilities

Нет изменений поведения спецификации: внутренняя раскладка и поиск множителя не меняют API-контракт `makeMap`/`find`.

## Impact

`libs/staticHash` (header, README, tests), CMake, root README.
