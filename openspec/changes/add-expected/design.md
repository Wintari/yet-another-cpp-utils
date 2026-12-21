# Design

## Context

Мотивация — в `proposal.md`, контракт — в `specs/expected/spec.md`. Проект уже задаёт C++20 через `cppUtils.cmake` (`cxx_std_20`), использует clang64 23.1.8 и header-only библиотеки. Нужна первая библиотека в `libs/expected` без внешних зависимостей; исключения в проекте запрещены.

## Goals / Non-Goals

**Goals:**

- Один публичный заголовок `include/yautils/expected.hpp` с namespace `yautils`.
- Минимальный набор: `Expected<ValueT, ErrorT>`, `Expected<void, ErrorT>`, `Unexpected<ErrorT>`, доступ, `valueOr`/`errorOr`, `emplace`, `swap`, `map`, `mapError`, `andThen`, `orElse`.
- C++20-концепты вместо `enable_if`; все операции noexcept; сборка с `-fno-exceptions`. Концепты результата проверяют конструируемость только для reference-returning callback (prvalue `Expected` допускается за счёт guaranteed copy elision); `map` исключает `Expected`/`Unexpected`/`UnexpectTag`/`std::in_place_t` как value-результат, а `mapError` принимает любой конструктивный error-результат (включая теги) через отдельный `MappedError`.
- `map`/`mapError` поддерживают callback, возвращающий ссылку: результат приводится к value-типу и копируется/перемещается. Callback с `void`-результатом не поддерживается.
- Стиль имён: camelCase для функций и переменных, CamelCase для типов; snake_case запрещён.

**Non-Goals:**

- Полный паритет со `std::expected` C++23, сравнения, hash, allocator-aware API, `ValueT&` и конвертация из `Expected<OtherValueT, OtherErrorT>`.
- Поддержка компиляторов без C++20 и ручная реализация хранения через union.

## Decisions

### Хранение и инвариант

`std::variant<ValueT, ErrorT>` — простое и корректное хранение; для `Expected<void, ErrorT>` — `std::variant<std::monostate, ErrorT>`. Индекс 0 означает значение, индекс 1 — ошибку. Ручной union отвергнут ради простоты. При `-fno-exceptions` исключения не могут нарушить инвариант; фатальный путь библиотеки — `std::terminate`.

### Публичный API

Заголовок — `libs/expected/include/yautils/expected.hpp` (namespace `yautils`). `Unexpected<ErrorT>` — обёртка с `error()`, `makeUnexpected` выводит тип. `UnexpectTag`/`unexpect` — тег для in-place ошибки (CamelCase для типа, camelCase для значения). `value()` в ошибочном состоянии нарушает предусловие и вызывает `std::terminate`; исключающий класс `BadExpectedAccess` удалён.

Все публичные операции помечены `noexcept`; шаблонный `Expected` и его тест собираются с `-fno-exceptions` (target_compile_options для Clang/GNU). Никаких `throw` в коде нет.

Конструкторы значений и ошибок ограничены `std::constructible_from` и `std::convertible_to`; value-конструктор `explicit(not std::convertible_to<OtherValueT, ValueT>)`. Шаблонный конструктор не участвует для `Expected`, `Unexpected`, `in_place_t`, `UnexpectTag`. Конструкторы из `Unexpected` — explicit. Имена функций: `hasValue`, `valueOr`, `errorOr`, `mapError`, `andThen`, `orElse`; типы: `Expected`, `Unexpected`, `UnexpectTag`.

### Именование

`clang-format` управляет только форматированием, не именами. Правила добавлены в `.clang-tidy` через `readability-identifier-naming`: верхний CamelCase для типов/алиасов/шаблонных параметров, camelCase для функций, методов, переменных, параметров и членов; допускается namespace в camelCase. Snake_case запрещён. Шаблонные параметры именуются значаще (`ValueT`, `ErrorT`, `OtherValueT`, `FuncT`), а не одной буквой. Логические операторы записываются словами `and`, `or`, `not`; `&&` остаётся только для rvalue-ссылок.

### CMake

Объявления библиотек — прямо в корневом `CMakeLists.txt`: `cpp_utils_declare_library(expected)` (отдельного `libraries.cmake` нет). `libs/expected/CMakeLists.txt` вызывает `cpp_utils_library(expected)`, `cpp_utils_add_test(expected tests/expectedTests.cpp)`, `cpp_utils_install(expected)`. C++ namespace — `yautils`; CMake-хелперы и target остаются с префиксом `cpp_utils` как часть существующего модуля. Проектные CMake-файлы — camelCase: `cmake/cppUtils.cmake`, `cmake/cppUtilsConfig.cmake.in`; устанавливаемые имена пакета оставлены в конвенционном для CMake snake_case: `cpp_utils-config.cmake`, `cpp_utils-config-version.cmake`, `cpp_utils-targets.cmake`. К `cpp_utils_expected` добавляется `-fno-exceptions` для Clang/GNU.

## Risks / Trade-offs

- Безусловный `noexcept` означает, что исключение из ValueT/ErrorT или callback вызывает `std::terminate`; это соответствует политике проекта «исключения запрещены».
- `std::variant` хранит лишний дискриминант; ручной union отвергнут ради простоты.
- API уже `std::expected` C++23: нет conversions/comparisons → не обещать полный паритет.
