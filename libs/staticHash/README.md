# staticHash

Header-only compile-time неизменяемая map для беззнаковых целочисленных ключей в namespace `yautils::staticHash`. Для небольших наборов строится perfect-hash fast path, а для остальных — открытая SoA Swiss-таблица; lookup не требует runtime-инициализации или аллокаций.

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

- `template <auto Entries> [[nodiscard]] consteval auto makeMap() noexcept` — строит таблицу для `Entries` типа `std::array<std::pair<KeyT, ValueT>, N>`; массив передаётся non-type template parameter (`makeMap<entries>()`).
- У таблицы есть `[[nodiscard]] constexpr ValueT const* find(KeyT key) const noexcept`: указатель на значение при попадании и `nullptr` при промахе. Ключ проверяется полностью; unchecked-lookup нет.
- Тип возвращаемой таблицы зависит от выбранного плана; используй `auto`, например `inline constexpr auto table = ...`. Тип можно передавать по ссылке/через `decltype`, но перечислять его вручную не нужно.
- `maxKeys` — публичная `inline constexpr std::size_t`, по умолчанию 1024. `N <= maxKeys`; при превышении — ошибка компиляции. `N=0` и `N=1` поддерживаются.
- `KeyT` — беззнаковый целочисленный тип (`std::is_unsigned_v`) не шире 64 бит, кроме `bool`; допустимы все значения, включая `0`.
- `ValueT` должен быть structural literal-типом: default construction, copy construction и copy assignment должны быть пригодны для constant expression (например, скаляр или агрегат с public-полями; `std::string_view` как NTTP-поле не подходит). Значения хранятся по значению.
- Дубликаты ключей, неподдерживаемые типы и `N > maxKeys` дают `static_assert` с диагностикой.

## Как строится таблица

Ёмкость округляется до степени двойки: `B = std::bit_ceil(N)`, доступны уровни `B`, `2B` и `4B`. Индекс считается сдвигом произведения ключа на 64-битный множитель, без modulo и деления.

- **PHF fast path (2 ≤ N ≤ 64).** Перебираются уровни и детерминированные нечётные множители из SplitMix64-последовательности. Для уровня проверяется, что все N ключей дают разные индексы. Бюджет попыток по уровням: 2–8 → `256 / 1024 / 2816`, 9–16 → `1024 / 3072`, 17–64 → `4096`. Найденный план хранит слот `{key, value, bool occupied}`; пустой слот определяется `occupied == false`, поэтому `0` — обычный допустимый ключ. Хэш не использует отдельный control-массив, поэтому попадание читает один слот. Для 8-байтовых key/value слот занимает 24 байта из-за alignment (сам `bool` — 1 байт).
- **Swiss fallback (и N > 64).** SoA-массивы `control`, `keys`, `values` на `4B` слотов, хэш — старшие биты `key * swissMix`, линейное пробирование. Отдельный `control` сохранён намеренно: локальный замер на N=256/1024 показал, что `Slot{key,value,bool}` (24 байта на 8+8) больше и медленнее (N=1024: 98 КБ / hit 3.90 / miss 2.97 против 69 КБ / 2.50 / 2.01); вариант AoS-данных с отдельным `control` тоже не быстрее SoA. Ограничения длины пробирования нет: при `4B > N` всегда есть пустой слот, поэтому корректный набор строящихся ключей всегда даёт таблицу. В худшем случае поиск может пройти до N слотов; это цена uncapped fallback, а не ошибка построения.

Если PHF не найден в бюджете, это не ошибка: таблица строится Swiss-путём. Для случайных ключей N=64 с бюджетом 4096 примерно в половине случаев срабатывает PHF, остальные уходят в Swiss; для меньших N доля PHF выше.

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

Для Clang цель добавляет `-fconstexpr-steps=8000000`: штатного лимита 1M не хватает на seed-поиск PHF. GCC-сборка должна использовать достаточный `-fconstexpr-ops-limit` (стандартный лимит рассчитан с запасом); при подключении заголовка без CMake-цели задай `YAUTILS_STATIC_HASH_MAX_KEYS` и лимит constexpr самостоятельно.

Заголовок использует значение `YAUTILS_STATIC_HASH_MAX_KEYS` для объявления `maxKeys` и затем делает `#undef` (как reflect): после включения ориентируйся на `yautils::staticHash::maxKeys`. Для больших пользовательских лимитов может потребоваться увеличить `-fconstexpr-steps` (и аналогичный лимит GCC) сверх значения для default 1024.

Тесты: `libs/staticHash/tests/staticHashTests.cpp` (compile-time и runtime lookup, PHF-успех, принудительный Swiss-fallback, N=65/1024, разные ширины ключей, ключ `0` для singleton/PHF/Swiss) и `tests/compileFail/` (дубликаты, включая дубликат `0`, неподдерживаемые типы, превышение лимита). Отдельный ctest `cpp_utils_staticHash_customLimit64` проверяет header с `YAUTILS_STATIC_HASH_MAX_KEYS=64`: принимает 64 записи и ожидает `static_assert` на 65. Запуск: `ctest --test-dir build --output-on-failure`. Штатный набор рассчитан на `maxKeys=1024`; для другой CMake-сборки нужна отдельная build-директория с `BUILD_TESTING=OFF` или свой smoke.

## Ограничения

- Только целочисленные беззнаковые ключи; строк, enum, составных ключей и пользовательских hash/equality нет.
- Только неизменяемая key → value map; `Set`, insert/erase, итераторы и runtime-изменяемость не входят в v1.
- Гарантии O(1) в худшем случае нет: PHF — вероятностный и ограничен бюджетом; uncapped Swiss корректен всегда, но на состязательных ключах может иметь длинные цепочки.
- Ёмкость `4B` при N не степени двойки даёт 4–8×N слотов. Для 8-байтовых ключа и значения SoA Swiss занимает около 17 байт на слот (для N=1024 — примерно 68 КБ); PHF-слот — 24 байта.
- `makeMap` — только `consteval`: набор ключей и значений должен быть известен на этапе компиляции.
