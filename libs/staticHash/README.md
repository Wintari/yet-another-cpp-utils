# staticHash

Header-only compile-time неизменяемая map для беззнаковых целочисленных ключей. Публичный API — `yautils::makeMap` и `yautils::maxKeys` в namespace `yautils`; внутренние детали (`TableLayout`, `BuildPlan`, `PointerSwissMap` и другие) живут в `yautils::staticHashDetail` и не входят в публичный контракт. Для всех размеров N ≥ 2 один pointer-Swiss класс: makeMap ищет множитель с минимальной средней длиной пробирования (до perfect-раскладки), lookup не требует runtime-инициализации или аллокаций.

```cpp
#include "yautils/staticHash.hpp"

#include <array>
#include <cstdint>
#include <utility>

inline constexpr std::array entries {
    std::pair {0U, 500U},
    std::pair {1U, 100U},
    std::pair {4U, 400U},
    std::pair {9U, 900U},
};

inline constexpr auto table = yautils::makeMap<entries>();

static_assert(table.find(0U) != nullptr and *table.find(0U) == 500U);
static_assert(table.find(4U) != nullptr and *table.find(4U) == 400U);
static_assert(table.find(5U) == nullptr);
```

## API

- `template <auto entries> [[nodiscard]] consteval auto makeMap() noexcept` — строит таблицу для `entries` типа `std::array<std::pair<KeyT, ValueT>, N>`; массив передаётся non-type template parameter (`makeMap<entries>()`).
- У таблицы есть `[[nodiscard]] constexpr ValueT const* find(KeyT key) const noexcept`: указатель на значение при попадании и `nullptr` при промахе. Ключ проверяется полностью; unchecked-lookup нет.
- Тип возвращаемой таблицы зависит от размера и выбранного плана; используй `auto`, например `inline constexpr auto table = ...`. Тип можно передавать по ссылке/через `decltype`, но перечислять его вручную не нужно. Таблица **non-copyable и non-movable**; копировать её бессмысленно.
- `yautils::maxKeys` — публичная `inline constexpr std::size_t`, жёстко равная `1024`. Лимит задан кодом библиотеки и не настраивается CMake-переменной. `N <= maxKeys`; при `N > maxKeys` — ошибка компиляции с диагностикой, упоминающей `maxKeys`. `N=0` и `N=1` поддерживаются.
- `KeyT` — беззнаковый целочисленный тип (`std::is_unsigned_v`) не шире 64 бит, кроме `bool`; допустимы все значения, включая `0`.
- `ValueT` должен быть structural literal-типом: default construction, copy construction и copy assignment должны быть пригодны для constant expression (например, скаляр или агрегат с public-полями; `std::string_view` как NTTP-поле не подходит).
- **Владение значениями.** Значения остаются в объекте `entries` (template-argument object, статическое хранилище): таблица их **не копирует**. Слоты хранят только `const ValueT*` на соответствующие элементы `entries`, и `find` возвращает указатель на исходное значение, а не на копию. Время жизни значений совпадает со временем жизни template-argument object.
- Дубликаты ключей, неподдерживаемые типы и `N > maxKeys` дают `static_assert` с диагностикой.

## Как строится таблица

Для всех N ≥ 2 ёмкость фиксирована: `B = std::bit_ceil(N)`, `slotsCount = 4B`, `hashShift = 64 − log2(slotsCount)`. Все формулы раскладки собраны в одном `TableLayout<KeyT, entryCount>`: `slotsCount`, `hashShift`, `home(key, multiplier)` (старшие биты `key * hashMultiplier`, без modulo и деления) и `next(slot)` (линейное пробирование). `buildPlan`, конструктор таблицы и `find` используют только его. Для N=0 и N=1 остаются `EmptyMap` и `SingletonMap`.

Есть один тип таблицы — `PointerSwissMap<EntriesT, plan>` с двумя template-параметрами: типом массива записей и `BuildPlan {isPerfect, hashMultiplier}`. `KeyT`, `ValueT` и N выводятся из `EntriesT` через `EntryArrayTraits<EntriesT>`. Слоты приватные: `{KeyT key; const ValueT* value}`; массив слотов выровнен по `alignas(64)`; пустой слот — `nullptr`; отдельного bool/control нет. Таблица non-copyable/non-movable.

`makeMap<entries>()` разбит на три шага:

1. `validateEntries<entries>()` — `static_assert`-проверки поддержки ключа/значения, дубликатов и `N <= maxKeys`;
2. `buildPlan<entries>()` — подбор `hashMultiplier`:
   - `hashMultiplier = splitMix64(attempt * 0x9e3779b97f4a7c15 + 77) | 1` для попыток `1..budget`;
   - каждая попытка считается линейной вставкой всех ключей: сумма длин успешного пробирования; `totalProbes == N` означает perfect (нулевые коллизии);
   - при perfect поиск сразу останавливается, план получает `isPerfect = true`;
   - если бюджет исчерпан — выбирается кандидат с минимальной средней длиной пробирования, `isPerfect = false`.
3. `makeTable<EntriesT, plan>(entries)` — возвращает `EmptyMap`, `SingletonMap` или `PointerSwissMap<EntriesT, plan>`.

Бюджеты попыток (одна таблица из 10 значений; индекс — `std::countr_zero(std::bit_ceil(N)) − 1`; откалиброваны под Clang 23.1.8 с дефолтным лимитом 1 048 576 constexpr-шагов, без специальных флагов):

| bitceil(N) | 2 | 4 | 8 | 16 | 32 | 64 | 128 | 256 | 512 | 1024 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| attempts | 16384 | 8192 | 8192 | 4096 | 2048 | 1024 | 512 | 256 | 128 | 64 |

`buildPlan` вызывается только после проверки лимита и только для N ≥ 2, поэтому таблица покрывает все допустимые `bit_ceil(N)`; ветки с нулевым бюджетом и поиска за пределами 1024 нет.

`find` зависит от `if constexpr (plan.isPerfect)`: в perfect-режиме один слот и одно сравнение ключа; в остальных случаях линейное пробирование до `nullptr`. Ограничения длины пробирования нет: при `4B > N` всегда есть пустой слот.

## CMake

Цель `cpp_utils::staticHash` экспортирует include-путь и `cxx_std_20` (флаги `-fno-exceptions -fno-rtti` выставляет общая настройка библиотек `cpp_utils`):

```cmake
find_package(cpp_utils CONFIG REQUIRED)
target_link_libraries(app PRIVATE cpp_utils::staticHash)
```

Лимит не является опцией сборки: `yautils::maxKeys` всегда равен 1024. Заголовок самодостаточен — при подключении без CMake-цели не нужно определять никаких макросов. Специальные флаги для seed-поиска не нужны: раскладка должна укладываться в дефолтный лимит Clang 1 048 576 constexpr-шагов. GCC-сборка локально не проверялась.

Тесты: `libs/staticHash/tests/staticHashTests.cpp` (compile-time и runtime lookup, PHF-успех, принудительный pointer-Swiss fallback, N=65/1024, разные ширины ключей, ключ `0` для singleton/PHF/Swiss, non-copyable/non-movable asserts, белые ящики `staticHashDetail`: `buildPlan`, `TableLayout` и длинная цепочка через `PointerSwissMap<EntriesT, plan>`) и `tests/compileFail/` (дубликаты, включая дубликат `0`, неподдерживаемые типы, 1025 ключей с диагностикой про `maxKeys`). Запуск: `ctest --test-dir build --output-on-failure`.

## Ограничения

- Только целочисленные беззнаковые ключи; строк, enum, составных ключей и пользовательских hash/equality нет.
- Только неизменяемая key → value map; `Set`, insert/erase, итераторы и runtime-изменяемость не входят в v1.
- Жёсткий максимум — 1024 ключа; большие наборы надо разбивать.
- Гарантии O(1) в худшем случае нет: PHF — вероятностный и ограничен бюджетом; uncapped Swiss корректен всегда, но на состязательных ключах может иметь длинные цепочки.
- Ёмкость `4B` при N не степени двойки даёт 4–8×N слотов. Pointer-слот `{key, pointer}` занимает 16 байт при 8-байтовых key/value; N=64 — 4096 байт, N=1024 — 65 536 байт. `control`-массива нет ни для одного размера.
- `makeMap` — только `consteval`: набор ключей и значений должен быть известен на этапе компиляции.
