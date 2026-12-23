# Design

## Итоговая архитектура

Один класс:

```cpp
template <class KeyT, class ValueT,
          std::size_t entrysCount, std::size_t slotsCount,
          std::uint64_t hashMultiplier, bool isPerfect>
class PointerSwissMap : public NonCopyableTable;
```

- `slotsCount = 4 * bitceil(entrysCount)`, степень двойки;
- `hashShift = 64 - log2(slotsCount)` — `static constexpr`, не template-параметр;
- `hashMultiplier` — template-константа;
- `slots` и `Slot` приватные; публично только `find` (и конструктор);
- слот `{KeyT key; const ValueT* value}`; nullptr = пусто; значения в `Entries`;
- `isPerfect=true`: `find` делает одно сравнение ключа; `false`: линейное пробирование до nullptr.

## buildPlan

Для N≥2 всегда один уровень `slotsCount=4*bitceil(N)`. Для попыток 1..budget: multiplier = splitMix64(attempt * 0x9e3779b97f4a7c15 + 77) | 1. Попытка считается линейной вставкой N ключей; сумма длин успешного пробирования = totalProbes. `totalProbes == N` — perfect: план возвращается сразу. Иначе запоминается кандидат с минимальным totalProbes (первый при равенстве). По исчерпании — `isPerfect=false` с лучшим множителем.

Бюджеты попыток по `bitceil(N)` (измерено на Clang 23.1.8 без флагов, дефолт 1 048 576 шагов; worst-case duplicate-last стимул):

| bitceil | 2 | 4 | 8 | 16 | 32 | 64 | 128 | 256 | 512 | 1024 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| attempts | 16384 | 8192 | 8192 | 4096 | 2048 | 1024 | 512 | 256 | 128 | 64 |

Для bitceil>1024 поиск не выполняется (fallback multiplier = swissMix), чтобы не превышать дефолтный лимит.

## Почему так

- VTune: PHF64 — 82% Retiring, IPC 5.18, L1 miss 0.47%, memory-bound ~1.3%; pointer-Swiss64 — front-end bound 36.9%, L1 miss 0.28%. Узкое место — инструкции/ветвления, не кэш.
- Prehash SplitMix64/wyhash finalizer: VTune cycles/lookup 7.6–8.2 против 4.58 у multiply-only на N=1024, средняя проба почти та же (1.12–1.13). Не используем.
- Function-pointer view: 1.9–2.4× cycles/lookup против прямого static find; view с fn-ptr не делаем — makeMap возвращает сам map.
- Средняя vs медиана: медиана при нагрузке 25% всегда 1; средняя успешная проба — верная цель для seed-выбора.
- O(N²) hasDuplicateKeys не влезал в 1M для N=1024 → сортировка копии и проверка соседних ключей.

## Проверки

- `ctest` 32/32 с удалённым `-fconstexpr-steps`; compile-fail и customLimit64.
- clang-format, clang-tidy, cppcheck, openspec validate.
