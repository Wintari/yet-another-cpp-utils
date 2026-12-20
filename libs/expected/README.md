# expected

Минималистичная header-only реализация `expected` для C++20 в namespace `yautils`, вдохновлённая tl::expected. Без исключений: все операции noexcept, target собирается с `-fno-exceptions`.

```cpp
#include "yautils/expected.hpp"

yautils::Expected<int, const char*> parse(bool ok)
{
    if (ok) return 42;
    return yautils::Expected<int, const char*>(yautils::unexpect, "bad input");
}

auto result = parse(true).map([](int value) { return value * 2; });
if (result.hasValue()) { /* *result, result.value() */ }
```

## API

- `Expected<T, E>`, `Expected<void, E>`, `Unexpected<E>`, `makeUnexpected`, `unexpect` (тип `UnexpectTag`).
- Состояние: `hasValue()`, `operator bool`.
- Доступ: `value()`, `error()`, `operator*`, `operator->`, `valueOr`, `errorOr`.
- Изменение: `emplace`, `swap`.
- Цепочки: `map`, `mapError`, `andThen`, `orElse` для `&`, `const&`, `&&` и `const&&`.

Все конструкторы и операции — `noexcept`. Ошибочный `value()`/`error()` — нарушение предусловия: вызывается `std::terminate`, исключений нет. Конструкторы из `Unexpected` — explicit; обычный конструктор значения неявный, если `U` конвертируется в `T`.

## Ограничения

- Нет сравнений, hash, конвертации из `Expected<U, G>`, поддержки ссылок и C++23 `std::expected` паритета.
- Хранение — `std::variant<T, E>` (для `void` — `std::variant<std::monostate, E>`).
- Если конструктор T/E или callback пытается бросить исключение, оно превращается в `std::terminate` (исключения запрещены политикой проекта).

Тесты: `libs/expected/tests/expected_tests.cpp`; запускаются через `ctest --test-dir build --output-on-failure`.
