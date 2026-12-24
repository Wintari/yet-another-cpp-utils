# reflect

Минимальная header-only compile-time рефлексия простых агрегатов в namespace `yautils`. Разлагает `Body` в tuple ссылок на поля и даёт количество, типы, доступ по индексу и обход индексов. Без имён, offset, `source_location`, runtime-состояния и исключений.

```cpp
#include "yautils/reflect.hpp"

#include <concepts>
#include <tuple>

struct Body
{
    int         number;
    const char* text;
};

static_assert(yautils::fieldsCount<Body>() == 2);
static_assert(std::same_as<yautils::FieldType<0, Body>, int>);
static_assert(std::same_as<yautils::FieldsTuple<Body>, std::tuple<int, const char*>>);

Body body{1, "hello"};
yautils::getField<0>(body) = 42;

auto refs = yautils::fields(body);
std::get<0>(refs) += 1;  // mutable tuple of field references

yautils::forEachField(body, [](auto&... fields) {
    // fields are references to all fields in declaration order
});

yautils::forEachFieldIndex<Body>([](auto index) {
    constexpr auto fieldIndex = decltype(index)::value;
    // fieldIndex is the std::size_t index of this field
});
```

## API

- `fieldsCount<Body>()` — число direct public non-static data members; не `sizeof`.
- `maxFields` — публичная `inline constexpr std::size_t`; максимум полей, настроенный в CMake (по умолчанию 64).
- `fields(body)` — `std::tuple` ссылок на поля в порядке объявления; сохраняет cv-квалификацию и value category `body`.
- `FieldsTuple<Body>` — `std::tuple` объявленных типов полей без cvref (для type-level кода).
- `FieldType<Index, Body>` — объявленный тип поля без cvref; это `std::tuple_element_t<Index, FieldsTuple<Body>>`.
- `getField<Index>(body)` — ссылка на поле с сохранением cv/ref-категории `body`; эквивалент `std::get<Index>(fields(body))`.
- `forEachField(body, visitor)` — тонкая обёртка над `std::apply(visitor, fields(body))`: один вызов visitor’а со всеми ссылками на поля в порядке объявления; возвращает результат visitor’а.
- `forEachFieldIndex<Body>(visitor)` — type-level обход без объекта: принимает visitor по forwarding reference и вызывает его как lvalue (без копирования lvalue) с `std::integral_constant<std::size_t, Index>{}` для каждого поля в порядке объявления; возвращает `void`.

Все операции — `noexcept` и пригодны для вычисления на этапе компиляции; target собирается с `-fno-exceptions -fno-rtti`. `FieldsTuple`/`FieldType` — alias; `fields`, `getField`, `forEachField` и `forEachFieldIndex` — `constexpr`. `forEachField` сохраняет категории visitor’а и полей; `forEachFieldIndex` принимает visitor по forwarding reference, вызывает именованный visitor как lvalue и не копирует lvalue, поэтому изменения его состояния видны после вызова, а move-only rvalue тоже поддерживается; `fields(body)` возвращает tuple ссылок, поэтому его нельзя хранить дольше самого `body`.

## Ограничения

- Только не-union простой агрегат: `0..maxFields` public direct data members, без базовых классов, direct-массивов, ссылок и bit-field.
- Индекс вне диапазона, неагрегат, >`maxFields` полей и неподдерживаемые формы (union, base с собственными полями, direct-массив, ссылка, bit-field) дают ошибку компиляции.
- Известное исключение: класс без собственных полей с единственным base может быть принят как плоский агрегат; такая форма вне контракта и не гарантированно диагностируется.
- `const`-поля допустимы: `FieldType` снимает top-level cv, `getField` возвращает const-ссылки.
- Нет имён полей, `typeName`, `enumName`, `offsetOf`, `sizeOf` и указателей на поля.
- Поля должны допускать aggregate-инициализацию через пробный тип; экзотические формы диагностируются на этапе компиляции. Непустой агрегат, который из-за этого не удаётся пробовать, не считается агрегатом с нулём полей.
- Вложенные Grouped-типы отражаются отдельно: `FieldType<N, Outer>` — тип вложенного `Body`, а не его поля.

## Генерация и лимит полей

Перегрузки `yautils::reflectDetail::fieldsImpl` и `forwardField` не входят в исходный `reflect.hpp`: при configure CMake запускает `cmake/generateFields.cmake` (только CMake, без Python) и пишет self-contained `yautils/detail/reflectFields.hpp` в `${CMAKE_CURRENT_BINARY_DIR}/generated/include`. Цель `cpp_utils::reflect` добавляет этот include path и compile definition, а при установке кладёт generated header рядом с остальными заголовками. `reflect.hpp` подключает его в самом верху через `#include <yautils/detail/reflectFields.hpp>` (путь от корня include-директорий). Поэтому `reflect.hpp` нужно подключать через CMake-цель; одного `include/` из checkout недостаточно.

Максимум полей задаётся cache-переменной `CPP_UTILS_REFLECT_MAX_FIELDS` (по умолчанию 64):

```powershell
cmake -S . -B build-max32 -G Ninja -DBUILD_TESTING=ON -DCPP_UTILS_REFLECT_MAX_FIELDS=32
```

CMake передаёт значение как define `YAUTILS_REFLECT_MAX_FIELDS`, `reflect.hpp` объявляет `inline constexpr std::size_t maxFields` и сразу делает `#undef`. Генератор покрывает перегрузки `0..maxFields`.

Тесты: `libs/reflect/tests/reflectTests.cpp`; negative compile-time кейсы — `libs/reflect/tests/compileFail/`. Запуск: `ctest --test-dir build --output-on-failure -R reflect`. Базовые тестовые типы требуют лимит не меньше 3, а 64-полевые проверки включаются через `if constexpr` только при `maxFields >= 64`, поэтому набор с `BUILD_TESTING=ON` работает и при нестандартном лимите, например `-DCPP_UTILS_REFLECT_MAX_FIELDS=8`; compileFail-агрегаты с 65 полями остаются ожидаемо падающими в обеих конфигурациях.
