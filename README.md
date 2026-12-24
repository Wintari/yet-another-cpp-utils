# yet-another-cpp-utils

> Небольшие C++20-библиотеки и CMake-каркас для них: `expected` (`yautils::Expected`), минимальная рефлексия `reflect` и compile-time хеш-таблицы `staticHash`.

| | |
|---|---|
| Slug | `yet-another-cpp-utils` |
| Статус | `active` |
| Стек | C++20, CMake ≥3.26 |

## Библиотеки

- [`libs/expected`](libs/expected/README.md) — минималистичный `Expected<ValueT, ErrorT>` и `Expected<void, ErrorT>` для C++20, без исключений: `map`, `mapError`, `andThen`, `orElse`, `valueOr` и др.
- [`libs/reflect`](libs/reflect/README.md) — `fieldsCount`, `fields`, `FieldsTuple`, `FieldType`, `getField` и `forEachField` для простых агрегатов до `maxFields` полей (по умолчанию 64).
- [`libs/staticHash`](libs/staticHash/README.md) — compile-time неизменяемая `yautils::staticHash` map для беззнаковых целочисленных ключей: pointer-слоты, perfect-hash fast path и uncapped Swiss linear probing.

## Процесс

Работаем по схеме **spec → test → code**: сначала фиксируем поведение в OpenSpec-спеке, затем тест, затем реализация. Подробности — `AGENTS.md` и `openspec/`.

## Цель

Общий дом для небольших независимых C++20-библиотек и CMake-каркаса. API строится на C++20 concepts, без исключений и RTTI: все операции noexcept, библиотеки компилируются с `-fno-exceptions -fno-rtti`, нарушение предусловия вызывает `std::terminate`. Имена: camelCase для функций, переменных, файлов и папок; CamelCase для типов; value-параметры шаблонов — camelCase; snake_case запрещён. Исключения — конвенционные имена инструментов (`CMakeLists.txt`, `README.md`, OpenSpec change-id и т.п.).

## Структура

```text
cmake/cppUtils.cmake             # declare → resolve → library/test/install helpers
cmake/cppUtilsConfig.cmake.in    # шаблон пакета для install/find_package
CMakeLists.txt                  # cpp_utils_declare_library(...) — декларации библиотек
libs/expected/                  # expected: include/yautils/expected.hpp
libs/reflect/                   # reflect: include/yautils/reflect.hpp + CMake-генератор полевых overloads
libs/staticHash/                # staticHash: include/yautils/staticHash.hpp
libs/README.md                  # как добавить под-библиотеку
openspec/                       # локальный OpenSpec-корень проекта
```

## Как добавить библиотеку

1. Добавь строку `cpp_utils_declare_library(<name> [REQUIRES ...])` прямо в корневой `CMakeLists.txt` (после `include(.../cmake/cppUtils.cmake)`). Это создаёт option `CPP_UTILS_WITH_<NAME>` (по умолчанию ON).
2. В `libs/<name>/CMakeLists.txt` вызови `cpp_utils_library(<name>)`, `cpp_utils_add_test(...)`, `cpp_utils_install(<name>)`.
3. Положи заголовки в `libs/<name>/include/yautils/`, тесты — в `libs/<name>/tests/`.

`cpp_utils_resolve()` включит требуемые зависимости (`REQUIRES`) автоматически, проверит циклы и подключит только включённые подпапки. Подробнее — `libs/README.md`.

## Checks

Запускать в окружении MSYS2 clang64 (`D:\msys64\clang64.exe`): там в PATH clang++, clangd, clang-format, clang-tidy, CMake и Ninja. DSH LSP использует `D:\msys64\clang64\bin\clangd.exe` — тот же тулчейн.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
ctest --test-dir build --output-on-failure
clang-format --style=file --dry-run -Werror libs\expected\include\yautils\expected.hpp libs\expected\tests\expectedTests.cpp libs\reflect\include\yautils\reflect.hpp libs\reflect\tests\reflectTests.cpp libs\staticHash\include\yautils\staticHash.hpp libs\staticHash\tests\staticHashTests.cpp
clang-tidy -p build libs\expected\tests\expectedTests.cpp libs\reflect\tests\reflectTests.cpp libs\staticHash\tests\staticHashTests.cpp
python runCppcheck.py --build-dir build
openspec validate --all
```

`runCppcheck.py` требует `cppcheck` (2.23.0) в PATH. Для `python runCppcheck.py` из PowerShell добавь `C:\Program Files\Cppcheck`, если его ещё нет в PATH.

CI также запускает job `lint` (Ubuntu 24.04) с зафиксированными `clang-format` 23.1.8 (pip), `clang-tidy-18` 18.1.3-1ubuntu1 и `cppcheck` 2.23.0 (собирается из тега исходников): форматирование, clang-tidy с `--warnings-as-errors=*` и `runCppcheck.py`.

Максимум полей `reflect` по умолчанию — 64; его можно переопределить при configure: `-DCPP_UTILS_REFLECT_MAX_FIELDS=32` (для нестандартного значения — отдельная build-директория с `BUILD_TESTING=OFF`; тесты рассчитаны на 64). Значение доступно как `yautils::reflect::maxFields`; generated header лежит в build и ставится вместе с библиотекой.

Максимум ключей `staticHash` по умолчанию — 1024; его можно переопределить: `-DCPP_UTILS_STATIC_HASH_MAX_KEYS=64` (тоже отдельная build-директория с `BUILD_TESTING=OFF`; тесты рассчитаны на 1024). Значение доступно как `yautils::staticHash::maxKeys`; цель добавляет compile definition и рассчитана на дефолтный constexpr-лимит компилятора.

## Ссылки

- OpenSpec: `openspec/specs/` (capability-спеки этого репозитория)
- Общие практики C++: хаб `yet-another-pet-projects` → `templates/cpp/PRACTICES.md`
