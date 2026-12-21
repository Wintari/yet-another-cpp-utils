# Proposal

## Why

Нужна небольшая header-only библиотека `yautils::staticHash` для compile-time построения неизменяемых map с положительными целочисленными ключами: поиск по ключу должен быть быстрее и предсказуемее обычных runtime-таблиц и не требовать инициализации или аллокаций. Исследования `ct-phmap` и `qlibs/mph` показывают, что для небольших N выгоден perfect-hash fast path, а для больших — Swiss open addressing с SoA-раскладкой; v1 фиксирует этот компромисс и даёт key → value (`Set` — позже). Вне рамок v1 остаются строковые и составные ключи, `Set`, изменение таблицы во время выполнения, итераторы, пользовательские hash/equality и внешние зависимости.

## What Changes

- Новая header-only библиотека `libs/staticHash` с заголовком `include/yautils/staticHash.hpp` в namespace `yautils::staticHash` и CMake-целью `cpp_utils::staticHash`.
- Публичный вход — `makeMap<Entries>()` (`consteval`) для `std::array<std::pair<KeyT, ValueT>, N>`; результат хранит таблицу в `inline constexpr`-данных, поддерживает `find(KeyT)` → `ValueT const*` (`nullptr` для отсутствующего ключа) и `noexcept`/`constexpr`. Конкретный тип результата зависит от выбранного плана; используется через `auto`.
- Ключи — положительные значения стандартных беззнаковых целых типов (не `bool`) до 64 бит; значения — structural literal-типы с constexpr-конструированием/копированием (default-constructible, copyable, copy-assignable), хранятся по значению. Дубликаты ключей, недопустимые типы и N > `maxKeys` диагностируются на этапе компиляции.
- Быстрый путь: one-level plain multiply-shift PHF с seed-поиском и последовательным перебором capacity-уровней `B`, `2B`, `4B` (`B = bit_ceil(N)`) в рамках ограниченного бюджета попыток; для N ≤ 64. PHF-таблица хранит `Slot{KeyT key; ValueT value;}` и проверяет ключ.
- Финальный fallback — uncapped SoA Swiss (`control_`/`keys_`/`values_`): при `M = 4B` и `M > N` вставка и поиск всегда завершаются, но в худшем случае длина пробирования не ограничена. Для N > 64 Swiss используется сразу.
- Убрать «no layout» для корректных наборов: Swiss-fallback гарантирует построение для любого набора из N различных положительных ключей (пока N ≤ `maxKeys`). PHF-лимиты попыток влияют только на выбор быстрого пути, а не на корректность.
- Ввести compile-time лимит `maxKeys` (по умолчанию 1024) через CMake cache `CPP_UTILS_STATIC_HASH_MAX_KEYS`, без генерации кода; при необходимости поднять `-fconstexpr-steps` для Clang в CMake-цели и задокументировать это.
- Добавить CMake-цель/тесты/установку, README библиотеки и проекта; покрыть compile-time и runtime lookup, пустую/одноэлементную таблицы, ключи разных размеров, fallback, дубликаты и negative compile tests.
- Не менять существующие `expected`/`reflect` и их API.

## Capabilities

### New Capabilities

- `static-hash`: compile-time неизменяемая key → value map для положительных целочисленных ключей с PHF fast path и Swiss fallback, ограниченная `maxKeys`.

### Modified Capabilities


## Impact

Затрагиваются `libs/staticHash`, корневой `CMakeLists.txt`, `cmake/cppUtils.cmake` (имена библиотек допускают camelCase), общий README/README библиотек, CI lint и тесты; существующие API не меняются. Внешних зависимостей нет; для Clang может понадобиться target-level `-fconstexpr-steps` из-за seed-поиска.
