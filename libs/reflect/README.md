# reflect

Минимальная header-only compile-time рефлексия простых агрегатов в namespace `yautils::reflect`. Разлагает `Body` в tuple ссылок на поля и даёт количество, типы, доступ по индексу и обход индексов. Без имён, offset, `source_location`, runtime-состояния и исключений.

```cpp
#include "yautils/reflect.hpp"

#include <concepts>
#include <tuple>

struct Body
{
    int         number;
    const char* text;
};

static_assert(yautils::reflect::fieldsCount<Body>() == 2);
static_assert(std::same_as<yautils::reflect::FieldType<0, Body>, int>);
static_assert(std::same_as<yautils::reflect::FieldsTuple<Body>, std::tuple<int, const char*>>);

Body body{1, "hello"};
yautils::reflect::getField<0>(body) = 42;

auto refs = yautils::reflect::fields(body);
std::get<0>(refs) += 1;  // mutable tuple of field references

yautils::reflect::forEachField<Body>([](auto index) {
    constexpr auto fieldIndex = decltype(index)::value;
    // ...
});
```

## API

- `fieldsCount<Body>()` — число direct public non-static data members; не `sizeof`.
- `fields(body)` — `std::tuple` ссылок на поля в порядке объявления; сохраняет cv-квалификацию и value category `body`.
- `FieldsTuple<Body>` — `std::tuple` объявленных типов полей без cvref (для type-level кода).
- `FieldType<Index, Body>` — объявленный тип поля без cvref; это `std::tuple_element_t<Index, FieldsTuple<Body>>`.
- `getField<Index>(body)` — ссылка на поле с сохранением cv/ref-категории `body`; эквивалент `std::get<Index>(fields(body))`.
- `forEachField<Body>(visitor)` — вызывает `visitor(std::integral_constant<std::size_t, Index>{})` по всем полям в порядке объявления.

Все операции — `noexcept` и пригодны для вычисления на этапе компиляции; target собирается с `-fno-exceptions -fno-rtti`. `FieldsTuple`/`FieldType` — alias; `fields`, `getField` и `forEachField` — `constexpr`. `forEachField` принимает visitor по значению и вызывает его как lvalue (rvalue-qualified `operator()` не поддерживается). `fields(body)` возвращает tuple ссылок, поэтому его нельзя хранить дольше самого `body`.

## Ограничения

- Только не-union простой агрегат: `0..64` public direct data members, без базовых классов, direct-массивов, ссылок и bit-field.
- Индекс вне диапазона, неагрегат, >64 полей и неподдерживаемые формы (union, base с собственными полями, direct-массив, ссылка, bit-field) дают ошибку компиляции.
- Известное исключение: класс без собственных полей с единственным base может быть принят как плоский агрегат; такая форма вне контракта и не гарантированно диагностируется.
- `const`-поля допустимы: `FieldType` снимает top-level cv, `getField` возвращает const-ссылки.
- Нет имён полей, `typeName`, `enumName`, `offsetOf`, `sizeOf` и указателей на поля.
- Поля должны допускать aggregate-инициализацию через пробный тип; экзотические формы диагностируются на этапе компиляции. Непустой агрегат, который из-за этого не удаётся пробовать, не считается агрегатом с нулём полей.
- Вложенные Grouped-типы отражаются отдельно: `FieldType<N, Outer>` — тип вложенного `Body`, а не его поля.

Тесты: `libs/reflect/tests/reflect_tests.cpp`; negative compile-time кейсы — `libs/reflect/tests/compile_fail/`. Запуск: `ctest --test-dir build --output-on-failure`.
