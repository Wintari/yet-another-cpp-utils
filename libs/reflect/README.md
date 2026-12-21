# reflect

Минимальная header-only compile-time рефлексия простых агрегатов в namespace `yautils::reflect`. Разлагает `Body` в поля: количество, тип, ссылку по индексу и обход индексов. Без имён, offset, `source_location`, runtime-состояния и исключений.

```cpp
#include "yautils/reflect.hpp"

#include <concepts>

struct Body
{
    int         number;
    const char* text;
};

static_assert(yautils::reflect::fieldCount<Body>() == 2);
static_assert(std::same_as<yautils::reflect::FieldType<0, Body>, int>);

Body body{1, "hello"};
yautils::reflect::get<0>(body) = 42;

yautils::reflect::forEachField<Body>([](auto index) {
    constexpr auto fieldIndex = decltype(index)::value;
    // ...
});
```

## API

- `fieldCount<Body>()` — число direct public non-static data members; не `sizeof`.
- `FieldType<Index, Body>` — объявленный тип поля без cvref.
- `get<Index>(body)` — ссылка на поле с сохранением cv/ref-категории `body`.
- `forEachField<Body>(visitor)` — вызывает `visitor(std::integral_constant<std::size_t, Index>{})` по всем полям в порядке объявления.

Все операции — `noexcept` и пригодны для вычисления на этапе компиляции; target собирается с `-fno-exceptions -fno-rtti`. `FieldType` — alias; `get` и `forEachField` — `constexpr`. `forEachField` принимает visitor по значению и вызывает его как lvalue (rvalue-qualified `operator()` не поддерживается).

## Ограничения

- Только не-union простой агрегат: `0..64` public direct data members, без базовых классов, direct-массивов, ссылок и bit-field.
- Индекс вне диапазона, неагрегат, >64 полей и неподдерживаемые формы (union, base с собственными полями, direct-массив, ссылка, bit-field) дают ошибку компиляции.
- Известное исключение: класс без собственных полей с единственным base может быть принят как плоский агрегат; такая форма вне контракта и не гарантированно диагностируется.
- `const`-поля допустимы: `FieldType` снимает top-level cv, `get` возвращает const-ссылки.
- Нет имён полей, `typeName`, `enumName`, `offsetOf`, `sizeOf` и указателей на поля.
- Поля должны допускать aggregate-инициализацию через пробный тип; экзотические формы диагностируются на этапе компиляции.
- Вложенные Grouped-типы отражаются отдельно: `FieldType<N, Outer>` — тип вложенного `Body`, а не его поля.

Тесты: `libs/reflect/tests/reflect_tests.cpp`; negative compile-time кейсы — `libs/reflect/tests/compile_fail/`. Запуск: `ctest --test-dir build --output-on-failure`.
