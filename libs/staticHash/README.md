# staticHash

Header-only compile-time неизменяемая map для беззнаковых целочисленных ключей. Публичный API — `yautils::staticHash::makeMap` и `yautils::staticHash::maxKeys` в namespace `yautils::staticHash`; внутренние детали (`TableLayout`, `BuildPlan`, `Map` и другие) живут в `yautils::staticHash::details` и не входят в публичный контракт. У каждой публичной сущности свой заголовок: `yautils/staticHash/makeMap.hpp` и `yautils/staticHash/maxKeys.hpp`. Для всех размеров N ≥ 2 одна таблица `Map`: `makeMap` выбирает план с минимальным максимумом успешной пробы (`maxProbe`), при возможности уменьшает perfect-таблицу до `2B`/`B`, а lookup всегда проверяет не более `maxProbe` слотов. Runtime-инициализации или аллокаций нет.

```cpp
#include "yautils/staticHash/makeMap.hpp"
#include "yautils/staticHash/maxKeys.hpp"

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
- Тип возвращаемой таблицы зависит от размера и выбранного плана; используй `auto`, например `inline constexpr auto table = ...`. Тип можно передавать по ссылке/через `decltype`, но перечислять его вручную не нужно. Таблица **non-copyable и non-movable**; копировать её бессмысленно.
- `yautils::staticHash::maxKeys` — публичная `inline constexpr std::size_t`, жёстко равная `1024`. Лимит задан кодом библиотеки и не настраивается CMake-переменной. `N <= maxKeys`; при `N > maxKeys` — ошибка компиляции с диагностикой, упоминающей `maxKeys`. `N=0` и `N=1` поддерживаются.
- `KeyT` — беззнаковый целочисленный тип (`std::is_unsigned_v`) не шире 64 бит, кроме `bool`; допустимы все значения, включая `0`.
- `ValueT` должен быть structural literal-типом: default construction, copy construction и copy assignment должны быть пригодны для constant expression (например, скаляр или агрегат с public-полями; `std::string_view` как NTTP-поле не подходит).
- **Владение значениями.** Значения остаются в объекте `entries` (template-argument object, статическое хранилище): таблица их **не копирует**. Слоты хранят только `const ValueT*` на соответствующие элементы `entries`, и `find` возвращает указатель на исходное значение, а не на копию. Время жизни значений совпадает со временем жизни template-argument object.
- Дубликаты ключей, неподдерживаемые типы и `N > maxKeys` дают `static_assert` с диагностикой.

## Как строится таблица

Для N ≥ 2 `B = std::bit_ceil(N)`. Обычная ёмкость кандидатов — `4B`, но perfect-план может занять `2B` или `B`. `TableLayout<KeyT, slotsCount>` хранит `slotsCount`, `hashShift = 64 − log2(slotsCount)`, `home(key, multiplier)` (старшие биты `key * hashMultiplier`) и `next(slot)` (линейное пробивание). `buildPlan`, конструктор таблицы и `find` используют только его. Для N=0 и N=1 остаются `EmptyMap` и `SingletonMap`.

Есть один тип таблицы — `Map<EntriesT, plan>` с двумя template-параметрами: типом массива записей и `BuildPlan {hashMultiplier, slotsCount, maxProbe}`. `KeyT`, `ValueT` и N выводятся из `EntriesT` через `EntryArrayTraits<EntriesT>`. Слоты приватные: `{KeyT key; const ValueT* value}`; массив слотов выровнен по `alignas(64)`; пустой слот — `nullptr`; отдельного bool/control нет. Таблица non-copyable/non-movable.

`makeMap<entries>()` разбит на три шага:

1. `validateEntries<entries>()` — `static_assert`-проверки поддержки ключа/значения, дубликатов и `N <= maxKeys`;
2. `buildPlan<entries>()` — подбор множителя:
   - `hashMultiplier = splitMix64(attempt * 0x9e3779b97f4a7c15 + 77) | 1` для попыток `1..budget`;
   - каждая попытка — линейная вставка всех ключей; считаются максимум успешной пробы (`maxProbe`) и сумма успешных проб (`totalProbes`, средняя = `totalProbes / N`);
   - кандидат отбрасывается при `probes > bestMaxProbe`; если уже `candidateMaxProbe == bestMaxProbe` и `candidateTotalProbes >= bestTotalProbes`, он тоже не может выиграть;
   - побеждает лексикографический минимум `(maxProbe, totalProbes)`: сначала минимальный `maxProbe`, при равенстве — минимальная средняя проба; при полном равенстве остаётся раньше найденный план;
   - если лучший `maxProbe == 1` (perfect) найден на `4B`, оставшиеся попытки проверяют perfect-раскладки на `2B` и `B`; выбирается самая маленькая perfect-ёмкость, а если её нет — остаётся perfect большего размера. Non-perfect меньшего размера никогда не выбирается вместо perfect большего;
   - если perfect не найден — остаётся лучший по `maxProbe` план на `4B`.
3. `makeTable<EntriesT, plan>(entries)` — возвращает `EmptyMap`, `SingletonMap` или `Map<EntriesT, plan>`.

Бюджеты попыток (одна таблица из 10 значений; индекс — `std::countr_zero(std::bit_ceil(N)) − 1`; исходная таблица снова укладывается после рефакторинга: контрольный probe — 942 003 из 1 048 576 constexpr-шагов; Clang 23.1.8, без специальных флагов):

| bitceil(N) | 2 | 4 | 8 | 16 | 32 | 64 | 128 | 256 | 512 | 1024 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| attempts | 16384 | 8192 | 8192 | 4096 | 2048 | 1024 | 512 | 256 | 128 | 64 |

`buildPlan` вызывается только после проверки лимита и только для N ≥ 2, поэтому таблица покрывает все допустимые `bit_ceil(N)`.

`find` всегда выполняет один цикл `probe = 0..plan.maxProbe-1` от `home`: при совпадении ключа возвращается `value`, после `maxProbe` проверок — `nullptr`. Для `maxProbe == 1` это ровно один домашний слот. Отдельных веток для perfect/unroll/fallback и неограниченного цикла больше нет; `maxProbe` — constexpr-граница, поэтому компилятор сам решает, разворачивать ли цикл. Если за `maxProbe` проверок ключ не найден, `find` возвращает `nullptr`.

## CMake

Цель `cpp_utils::staticHash` экспортирует include-путь и `cxx_std_20` (флаги `-fno-exceptions -fno-rtti` выставляет общая настройка библиотек `cpp_utils`):

```cmake
find_package(cpp_utils CONFIG REQUIRED)
target_link_libraries(app PRIVATE cpp_utils::staticHash)
```

Лимит не является опцией сборки: `yautils::staticHash::maxKeys` всегда равен 1024. Заголовки самодостаточны — при подключении без CMake-цели не нужно определять никаких макросов. Специальные флаги для seed-поиска не нужны: раскладка должна укладываться в дефолтный лимит Clang 1 048 576 constexpr-шагов. GCC-сборка локально не проверялась.

Тесты: `libs/staticHash/tests/staticHashTests.cpp` (compile-time и runtime lookup, perfect-успех, bounded lookup с длинной цепочкой, N=65/256/1024, разные ширины ключей, ключ `0` для singleton/perfect/bounded, non-copyable/non-movable asserts, белые ящики `yautils::staticHash::details`: `buildPlan`, `TableLayout` и длинная цепочка через `Map<EntriesT, plan>`) и `tests/compileFail/` (дубликаты, включая дубликат `0`, неподдерживаемые типы, 1025 ключей с диагностикой про `maxKeys`). Запуск: `ctest --test-dir build --output-on-failure`.

## Ограничения

- Только целочисленные беззнаковые ключи; строк, enum, составных ключей и пользовательских hash/equality нет.
- Только неизменяемая key → value map; `Set`, insert/erase, итераторы и runtime-изменяемость не входят в v1.
- Жёсткий максимум — 1024 ключа; большие наборы надо разбивать.
- Гарантии O(1) в худшем случае нет: perfect-план вероятностный и ограничен бюджетом; bounded lookup корректен всегда, но на состязательных ключах `maxProbe` может быть большим.
- Обычная ёмкость `4B` при N не степени двойки даёт 4–8×N слотов; perfect-план может использовать `2B` или `B`. Pointer-слот `{key, pointer}` занимает 16 байт при 8-байтовых key/value; N=64 — 4096 байт, N=1024 — 65 536 байт (perfect — до 16 384 байт при `B`). `control`-массива нет ни для одного размера.
- `makeMap` — только `consteval`: набор ключей и значений должен быть известен на этапе компиляции.
