# reflect

Минимальная compile-time рефлексия простых агрегатов: количество полей, tuple ссылок, доступ по индексу и обход. Без имён, offset, `source_location`, RTTI и runtime-состояния.

```cpp
#include <yautils/reflect.hpp>

struct Body { int number; const char* text; };

static_assert(yautils::fieldsCount<Body>() == 2);
static_assert(std::same_as<yautils::FieldType<1, Body>, const char*>);

Body body {1, "hello"};
yautils::getField<0>(body) = 42;
yautils::forEachField(body, [](int& number, const char*& text) { /* ... */ });
```

## API

- `fieldsCount<Body>()` — число direct public non-static data members;
- `fields(body)` — `std::tuple` ссылок на поля в порядке объявления (сохраняет cv и категорию значения);
- `FieldsTuple<Body>`, `FieldType<Index, Body>` — типы полей без cvref;
- `getField<Index>(body)` — доступ к полю по индексу;
- `forEachField(body, visitor)` — вызов visitor со всеми ссылками на поля;
- `forEachFieldIndex<Body>(visitor)` — обход индексов как `std::integral_constant<std::size_t, Index>`;
- `maxFields` — настроенный лимит (по умолчанию 64).

## Возможности и ограничения

- поддерживаются простые не-union агрегаты: `0..maxFields` public direct полей, без базовых классов, массивов, ссылок и bit-field;
- невалидные типы отсекаются constraints (`requires`), неподдерживаемые формы — `static_assert` с диагностикой;
- все функции `noexcept` и пригодны для вычисления на этапе компиляции;
- лимит полей меняется configure-переменной `CPP_UTILS_REFLECT_MAX_FIELDS` (любое положительное целое);
- для подключения нужна CMake-цель: она выставляет generated header и `YAUTILS_REFLECT_MAX_FIELDS`.

## CMake

```cmake
target_link_libraries(app PRIVATE yautils::reflect)
```

Менять лимит: `cmake -S . -B build -DCPP_UTILS_REFLECT_MAX_FIELDS=32`.
