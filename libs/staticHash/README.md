# staticHash

Header-only compile-time неизменяемая map для беззнаковых целочисленных ключей в namespace `yautils::staticHash`. Для всех размеров N ≥ 2 один pointer-Swiss класс: makeMap ищет множитель с минимальной средней длиной пробирования (до perfect-раскладки), lookup не требует runtime-инициализации или аллокаций.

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

inline constexpr auto table = yautils::staticHash::makeMap<entries>();

static_assert(table.find(0U) != nullptr and *table.find(0U) == 500U);
static_assert(table.find(4U) != nullptr and *table.find(4U) == 400U);
static_assert(table.find(5U) == nullptr);
```

## API

- `template <auto entries> [[nodiscard]] consteval auto makeMap() noexcept` — строит таблицу для `entries` типа `std::array<std::pair<KeyT, ValueT>, N>`; массив передаётся non-type template parameter (`makeMap<entries>()`).
- У таблицы есть `[[nodiscard]] constexpr ValueT const* find(KeyT key) const noexcept`: указатель на значение при попадании и `nullptr` при промахе. Ключ проверяется полностью; unchecked-lookup нет.
- Тип возвращаемой таблицы зависит от выбранного плана; используй `auto`, например `inline constexpr auto table = ...`. Тип можно передавать по ссылке/через `decltype`, но перечислять его вручную не нужно. Таблица **non-copyable и non-movable**; копировать её бессмысленно.
- `maxKeys` — публичная `inline constexpr std::size_t`, по умолчанию 1024. `N <= maxKeys`; при превышении — ошибка компиляции. `N=0` и `N=1` поддерживаются.
- `KeyT` — беззнаковый целочисленный тип (`std::is_unsigned_v`) не шире 64 бит, кроме `bool`; допустимы все значения, включая `0`.
- `ValueT` должен быть structural literal-типом: default construction, copy construction и copy assignment должны быть пригодны для constant expression (например, скаляр или агрегат с public-полями; `std::string_view` как NTTP-поле не подходит). Значения не копируются в таблицу: слоты хранят `const ValueT*` на элементы `Entries` (template-parameter object имеет статическое хранилище).
- Дубликаты ключей, неподдерживаемые типы и `N > maxKeys` дают `static_assert` с диагностикой.

## Как строится таблица

Для всех N ≥ 2 ёмкость фиксирована: `B = std::bit_ceil(N)`, `slotsCount = 4B` (вычисляется в классе из `entrysCount`, не передаётся template-параметром); `hashShift = 64 − log2(slotsCount)`. Индекс — старшие биты `key * hashMultiplier`, без modulo и деления. Для N=0 и N=1 остаются EmptyMap и SingletonMap.

Есть один тип таблицы — PointerSwissMap с приватными слотами `{KeyT key; const ValueT* value}`. Указатель ведёт на элемент `Entries`; пустой слот — `nullptr`; отдельного bool/control нет. Таблица non-copyable/non-movable.

`makeMap<entries>()` вызывает `buildPlan`:

- `hashMultiplier = splitMix64(attempt * 0x9e3779b97f4a7c15 + 77) | 1` для попыток `1..budget`;
- каждая попытка считается линейной вставкой всех ключей: сумма длин успешного пробирования; `totalProbes == N` означает perfect (нулевые коллизии);
- при perfect поиск сразу останавливается, план получает `isPerfect = true`;
- если бюджет исчерпан — выбирается кандидат с минимальной средней длиной пробирования, `isPerfect = false`.

Бюджеты попыток (бит ceil(N) → попыток; откалиброваны под Clang 23.1.8 с дефолтным лимитом 1 048 576 constexpr-шагов, без специальных флагов):

| bitceil(N) | 2 | 4 | 8 | 16 | 32 | 64 | 128 | 256 | 512 | 1024 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| attempts | 16384 | 8192 | 8192 | 4096 | 2048 | 1024 | 512 | 256 | 128 | 64 |

Для N с `bitceil(N) > 1024` поиск не запускается (бюджет 0): используется swissMix как fallback, т.е. таблица остаётся корректной, но без подбора множителя.

`find` зависит от `if constexpr (isPerfect)`: в perfect-режиме один слот и одно сравнение ключа; в остальных случаях линейное пробирование до `nullptr`. Ограничения длины пробирования нет: при `4B > N` всегда есть пустой слот.

## CMake

Цель `cpp_utils::staticHash` экспортирует include-путь, compile definition `YAUTILS_STATIC_HASH_MAX_KEYS` и `cxx_std_20`:

```cmake
find_package(cpp_utils CONFIG REQUIRED)
target_link_libraries(app PRIVATE cpp_utils::staticHash)
```

Лимит ключей задаётся cache-переменной `CPP_UTILS_STATIC_HASH_MAX_KEYS` (по умолчанию 1024):

```powershell
cmake -S . -B build-max64 -G Ninja -DBUILD_TESTING=OFF -DCPP_UTILS_STATIC_HASH_MAX_KEYS=64
```

Специальные флаги для seed-поиска не нужны: раскладка должна укладываться в дефолтный лимит Clang 1 048 576 constexpr-шагов. GCC-сборка локально не проверялась; при подключении заголовка без CMake-цели задай `YAUTILS_STATIC_HASH_MAX_KEYS` самостоятельно.

Заголовок использует значение `YAUTILS_STATIC_HASH_MAX_KEYS` для объявления `maxKeys` и затем делает `#undef` (как reflect): после включения ориентируйся на `yautils::staticHash::maxKeys`. Для значений больше 1024 seed-поиск отключается, чтобы не выходить за дефолтный constexpr-лимит.

Тесты: `libs/staticHash/tests/staticHashTests.cpp` (compile-time и runtime lookup, PHF-успех, принудительный pointer-Swiss fallback, N=65/1024, разные ширины ключей, ключ `0` для singleton/PHF/Swiss, non-copyable/non-movable asserts) и `tests/compileFail/` (дубликаты, включая дубликат `0`, неподдерживаемые типы, превышение лимита). Отдельный ctest `cpp_utils_staticHash_customLimit64` проверяет header с `YAUTILS_STATIC_HASH_MAX_KEYS=64`: принимает 64 записи и ожидает `static_assert` на 65. Запуск: `ctest --test-dir build --output-on-failure`. Штатный набор рассчитан на `maxKeys=1024`; для другой CMake-сборки нужна отдельная build-директория с `BUILD_TESTING=OFF` или свой smoke.

## Ограничения

- Только целочисленные беззнаковые ключи; строк, enum, составных ключей и пользовательских hash/equality нет.
- Только неизменяемая key → value map; `Set`, insert/erase, итераторы и runtime-изменяемость не входят в v1.
- Гарантии O(1) в худшем случае нет: PHF — вероятностный и ограничен бюджетом; uncapped Swiss корректен всегда, но на состязательных ключах может иметь длинные цепочки.
- Ёмкость `4B` при N не степени двойки даёт 4–8×N слотов. Pointer-слот `{key, pointer}` занимает 16 байт при 8-байтовых key/value; N=64 — 4096 байт, N=1024 — 65 536 байт. `control`-массива нет ни для одного размера.
- `makeMap` — только `consteval`: набор ключей и значений должен быть известен на этапе компиляции.
