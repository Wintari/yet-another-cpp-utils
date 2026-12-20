# Proposal

## Why

В C++20 ещё нет `std::expected`: ошибку приходится обрабатывать кодами возврата или `std::optional` без причины. В проекте исключения запрещены, поэтому нужен минималистичный header-only `Expected<ValueT, ErrorT>`: типобезопасно хранить значение или ошибку, строить цепочки без исключений и с `noexcept` API. Это первая конкретная библиотека в `yet-another-cpp-utils`; вне рамок — полный паритет со `std::expected` C++23, сравнения, ссылки и конвертация между специализациями `Expected`.

## What Changes

- Добавить header-only библиотеку `libs/expected` с `yautils::Expected<ValueT, ErrorT>`, специализацией `Expected<void, ErrorT>`, `yautils::Unexpected<ErrorT>`, `UnexpectTag`/`unexpect`, `makeUnexpected` и `std::terminate`-контрактом для ошибочного доступа.
- Реализовать API в camelCase: `hasValue`, `operator bool`, `value`, `error`, `operator*`, `operator->`, `valueOr`, `errorOr`, `emplace`, `swap`, а также value/error-конструкторы.
- Реализовать цепочки `map`, `mapError`, `andThen`, `orElse`; ограничить шаблоны C++20 concepts и сохранить корректные cv/ref-квалификации.
- Запретить исключения: все операции noexcept, библиотека компилируется с `-fno-exceptions`; нарушение предусловия доступа завершает программу через `std::terminate`, а не бросает.
- Добавить тесты, CMake-объявление `cpp_utils_declare_library(expected)` и документацию библиотеки. Имена: camelCase для функций/переменных, CamelCase для типов (проверка `readability-identifier-naming` в clang-tidy).

## Capabilities

### New Capabilities

- `expected`: семантика значения/ошибки, доступ, специализация `void` и монадические операции для C++20.

### Modified Capabilities

- `none`

## Impact

- Новые файлы — `libs/expected/{CMakeLists.txt,README.md,include/yautils/expected.hpp,tests/expected_tests.cpp}`; используется существующий `cpp_utils.cmake`.
- Внешних зависимостей нет; код требует C++20 и `-fno-exceptions`.
- Публичный API — в namespace `yautils`; README/AGENTS/CMake обновятся под первую библиотеку.
