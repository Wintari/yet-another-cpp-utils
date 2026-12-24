# expected

Минималистичная header-only реализация `expected` для C++20 в namespace `yautils`, вдохновлённая tl::expected. Без исключений: все операции `noexcept`, библиотека собирается с `-fno-exceptions -fno-rtti`.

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

Все перечисленные ниже имена публичного API находятся в namespace `yautils`:

- `Expected<ValueT, ErrorT>`, `Expected<void, ErrorT>`, `Unexpected<ErrorT>`, `makeUnexpected`, `unexpect` (тип `UnexpectTag`).
- Состояние: `hasValue()`, `operator bool`.
- Доступ: `value()`, `error()`, `operator*`, `operator->`, `valueOr`, `errorOr`.
- Изменение: `emplace`, `swap`.
- Цепочки: `map`, `mapError`, `andThen`, `orElse` для `&`, `const&`, `&&` и `const&&`. `andThen` и `orElse` принимают callback, возвращающий специализацию `Expected`; для `Expected<void, ErrorT>::orElse` результат обязан иметь `ValueType = void` (см. «Ограничения»).

Все конструкторы и операции — `noexcept`. Ошибочный `value()`/`error()` — нарушение предусловия: вызывается `std::terminate`, исключений нет. Конструкторы из `Unexpected` — explicit; обычный конструктор значения неявный, если `OtherValueT` конвертируется в `ValueT`.

## Ограничения

- Нет сравнений, hash, `Expected<ValueT&, ErrorT>`, конвертации из `Expected<OtherValueT, OtherErrorT>` и полного C++23 `std::expected` паритета.
- `Expected<void, ErrorT>::orElse` принимает только callback, возвращающий `Expected<void, OtherErrorT>`: успешный пустой `Expected` передаётся как пустой успех, а не как default-constructed значение другого типа. Callback, возвращающий `Expected<ValueT, OtherErrorT>` с `ValueT`, отличным от `void`, не участвует в overload resolution. Чтобы получить значение из успешного `Expected<void, ErrorT>`, используйте `andThen` или `map`; чтобы сменить только тип ошибки — `mapError`.
- `map`/`mapError` принимают callback, возвращающий объект или ссылку на объект: результат копируется/перемещается в `Expected`. Callback, возвращающий `void`, не поддерживается.
- Хранение — `std::variant<ValueT, ErrorT>` (для `void` — `std::variant<std::monostate, ErrorT>`).
- Если конструктор ValueT/ErrorT или callback пытается бросить исключение, оно превращается в `std::terminate` (исключения запрещены политикой проекта).

Тесты: `libs/expected/tests/expectedTests.cpp`; запускаются через `ctest --test-dir build --output-on-failure`.
