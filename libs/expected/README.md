# expected

Минималистичная header-only реализация `Expected<ValueT, ErrorT>` / `Expected<void, ErrorT>` для C++20. Без исключений: все операции `noexcept`, а нарушение предусловия (`value()` на ошибке, `error()` на значении) вызывает `std::terminate`.

```cpp
#include <yautils/expected.hpp>

yautils::Expected<int, const char*> parse(bool ok)
{
    if (ok) return 42;
    return yautils::Expected<int, const char*>(yautils::unexpect, "bad input");
}

auto doubled = parse(true).map([](int value) { return value * 2; });
if (doubled.hasValue()) { /* *doubled, doubled.value() */ }
```

## API

- типы: `Expected<ValueT, ErrorT>`, `Expected<void, ErrorT>`, `Unexpected<ErrorT>`, `makeUnexpected`, `unexpect`;
- состояние: `hasValue()`, `operator bool`;
- доступ: `value()`, `error()`, `operator*`, `operator->`, `valueOr`, `errorOr`;
- изменение: `emplace`, `swap`;
- цепочки: `map`, `mapError`, `andThen`, `orElse` для `&`, `const&`, `&&`, `const&&`.

`andThen`/`orElse` принимают callback, возвращающий `Expected`. `Expected<void, ErrorT>::orElse` пропускает только `Expected<void, OtherErrorT>`: успешный пустой результат остаётся успешным и не выдумывает значение.

## Ограничения

- нет сравнений, hash, `Expected<ValueT&, ErrorT>` и конверсий из `Expected<OtherValueT, OtherErrorT>`;
- `map`/`mapError` не принимают callback, возвращающий `void`;
- хранилище — `std::variant<ValueT, ErrorT>` (для `void` — `std::variant<std::monostate, ErrorT>`);
- если конструктор или callback пытается бросить исключение, программа завершается через `std::terminate`.

## CMake

```cmake
target_link_libraries(app PRIVATE yautils::expected)
```
