# yet-another-cpp-utils

> Небольшие C++20-библиотеки и CMake-каркас для них: `expected` (`yautils::Expected`), минимальная рефлексия `reflect`, compile-time хеш-таблицы `staticHash`, интрузивные контейнеры `intrusiveContainers`, интрузивный умный указатель `intrusivePtr`, блочный аллокатор и arena `allocators`.

| | |
|---|---|
| Slug | `yet-another-cpp-utils` |
| Статус | `active` |
| Стек | C++20, CMake ≥3.26 |

## Библиотеки

- [`libs/expected`](libs/expected/README.md) — минималистичный `Expected<ValueT, ErrorT>` и `Expected<void, ErrorT>` для C++20, без исключений: `map`, `mapError`, `andThen`, `orElse`, `valueOr` и др.
- [`libs/reflect`](libs/reflect/README.md) — `yautils::fieldsCount`, `yautils::fields`, `yautils::FieldsTuple`, `yautils::FieldType`, `yautils::getField` и `yautils::forEachField` для простых агрегатов до `maxFields` полей (по умолчанию 64).
- [`libs/staticHash`](libs/staticHash/README.md) — compile-time неизменяемая map `yautils::staticHash::makeMap` для беззнаковых целочисленных ключей: pointer-слоты, plan по `(maxProbe, средняя проба)`, perfect-hash fast path и bounded lookup; максимум — `yautils::staticHash::maxKeys` (1024).
- [`libs/intrusiveContainers`](libs/intrusiveContainers/README.md) — интрузивный односвязный список `yautils::intrusive::List`, а также `Stack` и `Queue` поверх него: ссылки хранятся в самих элементах, контейнеры не владеют элементами и не выделяют память.
- [`libs/intrusivePtr`](libs/intrusivePtr/README.md) — `yautils::intrusive::Ptr<ValueT>`, атомарный CRTP-счётчик `RefCounted<DerivedT>` и `make<ValueT>(...)`: владение без control block и отдельных аллокаций.
- [`libs/allocators`](libs/allocators/README.md) — `yautils::allocators::BlockAllocator<...>` с явным выравниванием и LIFO-повтором, нетемплейная bump-arena с `reset`, `create`/`createArray`, concept `BlockSource` и `makeArena`.

## Процесс

Работаем по схеме **spec → test → code**: сначала фиксируем поведение в OpenSpec-спеке, затем тест, затем реализация. Code-репозиторий живёт в контейнере `projects/yet-another-cpp-utils/`; инструкции — в соседнем `../AGENTS.md`, OpenSpec-store — в `../spec/` (store id `yet-another-cpp-utils`).

## Цель

Общий дом для небольших независимых C++20-библиотек и CMake-каркаса. API строится на C++20 concepts, без исключений и RTTI: все операции noexcept, библиотеки компилируются с `-fno-exceptions -fno-rtti`, нарушение предусловия вызывает `std::terminate`. Имена: camelCase для функций, переменных, файлов и папок; CamelCase для типов; value-параметры шаблонов — camelCase; snake_case запрещён. Заголовки проекта `yautils/...` подключаются через угловые скобки: `#include <yautils/...>`. Исключения — конвенционные имена инструментов (`CMakeLists.txt`, `README.md`, OpenSpec change-id и т.п.).

## Структура

```text
cmake/cppUtils.cmake             # declare → resolve → library/test/install helpers
cmake/cppUtilsConfig.cmake.in    # шаблон пакета для install/find_package
CMakeLists.txt                  # cpp_utils_declare_library(...) — декларации библиотек
libs/expected/                  # expected: include/yautils/expected.hpp
libs/reflect/                   # reflect: include/yautils/reflect.hpp + CMake-генератор полевых overloads
libs/staticHash/                # staticHash: include/yautils/staticHash/map.hpp
libs/intrusiveContainers/       # intrusiveContainers: include/yautils/intrusiveContainers/{link,list,stack,queue}.hpp
libs/intrusivePtr/              # intrusivePtr: include/yautils/intrusivePtr/{ptr,refCounted}.hpp
libs/allocators/                 # allocators: include/yautils/allocators/{blockAllocator,blockSource,arena}.hpp
libs/README.md                  # как добавить под-библиотеку
```

В code-репозитории нет `openspec/`, спек и changes: работа с ИИ и OpenSpec ведётся из контейнера проекта `projects/yet-another-cpp-utils/`, где лежат `AGENTS.md` и `spec/`. Команды OpenSpec запускай с `--store yet-another-cpp-utils`.

## Как добавить библиотеку

1. Добавь строку `cpp_utils_declare_library(<name> [REQUIRES ...])` прямо в корневой `CMakeLists.txt` (после `include(.../cmake/cppUtils.cmake)`). Это создаёт option `CPP_UTILS_WITH_<NAME>` (по умолчанию ON).
2. В `libs/<name>/CMakeLists.txt` вызови `cpp_utils_library(<name>)`, `cpp_utils_add_test(...)`, `cpp_utils_install(<name>)`.
3. Положи заголовки в `libs/<name>/include/yautils/<name>/` (отдельный header на сущность; `intrusiveContainers` и `intrusivePtr` делят namespace `yautils::intrusive`, `allocators` — `yautils::allocators`), тесты — в `libs/<name>/tests/`.

`cpp_utils_resolve()` включит требуемые зависимости (`REQUIRES`) автоматически, проверит циклы и подключит только включённые подпапки. Подробнее — `libs/README.md`.

## Checks

Запускать в окружении MSYS2 clang64 (`D:\msys64\clang64.exe`): там в PATH clang++, clangd, clang-format, clang-tidy, CMake и Ninja. DSH LSP использует `D:\msys64\clang64\bin\clangd.exe` — тот же тулчейн.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
ctest --test-dir build --output-on-failure
clang-format --style=file --dry-run -Werror libs\expected\include\yautils\expected.hpp libs\expected\tests\expectedTests.cpp libs\reflect\include\yautils\reflect.hpp libs\reflect\tests\reflectTests.cpp libs\staticHash\include\yautils\staticHash\map.hpp libs\staticHash\tests\staticHashTests.cpp libs\intrusiveContainers\include\yautils\intrusiveContainers\link.hpp libs\intrusiveContainers\include\yautils\intrusiveContainers\list.hpp libs\intrusiveContainers\include\yautils\intrusiveContainers\stack.hpp libs\intrusiveContainers\include\yautils\intrusiveContainers\queue.hpp libs\intrusiveContainers\tests\intrusiveContainersTests.cpp libs\intrusivePtr\include\yautils\intrusivePtr\ptr.hpp libs\intrusivePtr\include\yautils\intrusivePtr\refCounted.hpp libs\intrusivePtr\tests\intrusivePtrTests.cpp libs\allocators\include\yautils\allocators\blockSource.hpp libs\allocators\include\yautils\allocators\blockAllocator.hpp libs\allocators\include\yautils\allocators\arena.hpp libs\allocators\tests\allocationProbe.hpp libs\allocators\tests\testSupport.hpp libs\allocators\tests\blockAllocatorTests.cpp libs\allocators\tests\arenaTests.cpp libs\allocators\tests\arenaSecondTranslationUnit.cpp libs\allocators\tests\compileFail\alignmentNotPowerOfTwo.cpp libs\allocators\tests\compileFail\zeroAlignment.cpp libs\allocators\tests\compileFail\alignmentRoundingOverflow.cpp libs\allocators\tests\compileFail\alignmentTooSmall.cpp libs\allocators\tests\compileFail\blockBytesTooSmall.cpp libs\allocators\tests\compileFail\geometryOverflow.cpp libs\allocators\tests\compileFail\zeroBlocksPerChunk.cpp tests\installConsumer\main.cpp
clang-tidy -p build libs\expected\tests\expectedTests.cpp libs\reflect\tests\reflectTests.cpp libs\staticHash\tests\staticHashTests.cpp libs\intrusiveContainers\tests\intrusiveContainersTests.cpp libs\intrusivePtr\tests\intrusivePtrTests.cpp libs\allocators\tests\blockAllocatorTests.cpp libs\allocators\tests\arenaTests.cpp libs\allocators\tests\arenaSecondTranslationUnit.cpp
python runCppcheck.py --build-dir build
openspec validate --all --store yet-another-cpp-utils
```

`runCppcheck.py` требует `cppcheck` (2.23.0) в PATH. Для `python runCppcheck.py` из PowerShell добавь `C:\Program Files\Cppcheck`, если его ещё нет в PATH.

CI также запускает job `lint` (Ubuntu 24.04) с зафиксированными `clang-format` 23.1.8 (pip), `clang-tidy-18` 18.1.3-1ubuntu1 и `cppcheck` 2.23.0 (собирается из тега исходников): форматирование, clang-tidy с `--warnings-as-errors=*` и `runCppcheck.py`.

Максимум полей `reflect` по умолчанию — 64; его можно переопределить при configure: `-DCPP_UTILS_REFLECT_MAX_FIELDS=32`. Значение доступно как `yautils::maxFields`; generated header лежит в build и ставится вместе с библиотекой. Тесты учитывают текущий лимит, а CI дополнительно собирает и проверяет конфигурацию с лимитом 8.

Максимум ключей `staticHash` фиксирован в библиотеке — 1024; он доступен как `yautils::staticHash::maxKeys`. CMake-настройки `CPP_UTILS_STATIC_HASH_MAX_KEYS` больше нет: при `N > maxKeys` компиляция завершается ошибкой.

## Ссылки

- OpenSpec: `../spec/openspec/specs/` (capability-спеки в store `yet-another-cpp-utils`)
- Общие практики C++: хаб `yet-another-pet-projects` → `templates/cpp/PRACTICES.md`
