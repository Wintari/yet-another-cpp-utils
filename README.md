# yet-another-cpp-utils

> Каркас для небольших C++20-библиотек: CMake-модуль с декларациями, разрешением зависимостей и единообразными helper-вызовами.

| | |
|---|---|
| Slug | `yet-another-cpp-utils` |
| Статус | `active` |
| Стек | C++20, CMake ≥3.26 |

## Цель

Подготовить общий дом для небольших независимых C++20-библиотек и CMake-каркаса для них. Сейчас здесь только инфраструктура: конкретные библиотеки появятся отдельными задачами.

## Структура

```text
cmake/CppUtils.cmake            # declare → resolve → library/test/install helpers
cmake/libraries.cmake           # декларации библиотек и REQUIRES (пока пусто)
cmake/cpp_utilsConfig.cmake.in  # шаблон пакета для install/find_package
libs/                           # место под под-библиотеки (см. libs/README.md)
openspec/                       # локальный OpenSpec-корень проекта
```

## Как добавить библиотеку

1. Добавь `cpp_utils_declare_library(<name> [REQUIRES ...])` в `cmake/libraries.cmake`. Это создаёт option `CPP_UTILS_WITH_<NAME>` (по умолчанию ON).
2. В `libs/<name>/CMakeLists.txt` вызови `cpp_utils_library(<name>)`, `cpp_utils_add_test(...)`, `cpp_utils_install(<name>)`.
3. Положи заголовки в `libs/<name>/include/cpp_utils/`, тесты — в `libs/<name>/tests/`.

`cpp_utils_resolve()` включит требуемые зависимости (`REQUIRES`) автоматически, проверит циклы и подключит только включённые подпапки. Подробнее — `libs/README.md`.

## Checks

```powershell
cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
openspec validate --all
```

Сборка идёт в окружении MSYS2 clang64: `D:\msys64\clang64.exe` (там в PATH clang++, clangd, clang-format, clang-tidy, CMake и Ninja). DSH LSP использует `D:\msys64\clang64\bin\clangd.exe` — тот же тулчейн.

Пока библиотек и тестов нет, `ctest` запускать не на чем. После добавления первой библиотеки с тестами: `ctest --test-dir build --output-on-failure`, затем `python run_cppcheck.py --build-dir build`; форматирование и clang-tidy — по `.clang-format`/`.clang-tidy` (clang 23.1.8).

## Ссылки

- OpenSpec: `openspec/specs/` (capability-спеки этого репозитория)
- Общие практики C++: хаб `yet-another-pet-projects` → `templates/cpp/PRACTICES.md`
