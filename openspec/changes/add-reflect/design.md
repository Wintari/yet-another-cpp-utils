# Design

## Context

См. `proposal.md` — нужен минимальный compile-time слой для разложения DTO-агрегата на поля. Требования зафиксированы в `specs/reflect/spec.md`; они умышленно уже, чем у `qlibs/reflect`: только `fieldsCount`, `FieldType`, `FieldsTuple`, `fields`, `getField` и `forEachField`, без имён, offset, enum-рефлексии и `source_location`.

В проекте уже есть header-only библиотека `expected` и CMake-хелперы; новая библиотека должна следовать тем же правилам: C++20, namespace `yautils`, camelCase/CamelCase без snake_case, только `and`/`or`/`not`, `noexcept`, сборка с `-fno-exceptions` и `-fno-rtti`.

## Goals / Non-Goals

**Goals:**

- Дать compile-time разложение простого агрегата `Body` в tuple ссылок на поля: целочисленный тип-индекс, тип поля, доступ и обход.
- Обеспечить работу до 64 полей включительно и понятную compile-time диагностику за пределами контракта.
- Оставить API маленьким и независимым: без runtime-хранилища, без RTTI, без `source_location`, без внешних зависимостей.

**Non-Goals:**

- Имена полей, `typeName`, `enumName`, `hasMemberName`, `indexOf<"name">`.
- `offsetOf`, `sizeOf`, `alignOf`, указатели на поля и арифметика по байтам.
- Неагрегаты, base-классы, private/protected поля, ссылочные/массивные поля, >64 полей.
- Codegen DTO, интеграция с parser/Diameter, MPHF и `expected`.

## Decisions

### Публичный API

В `yautils::reflect` объявляются:

```cpp
template <class BodyT>
[[nodiscard]] consteval std::size_t fieldsCount() noexcept;

template <class BodyT>
[[nodiscard]] constexpr auto fields(BodyT&& body) noexcept;

template <class BodyT>
using FieldsTuple = /* std::tuple<FieldType<0, BodyT>, ...> */;

template <std::size_t Index, class BodyT>
[[nodiscard]] constexpr decltype(auto) getField(BodyT&& body) noexcept;

template <std::size_t Index, class BodyT>
using FieldType = std::remove_cvref_t<decltype(getField<Index>(std::declval<BodyT&>()))>;

template <class BodyT, class VisitorT>
constexpr void forEachField(VisitorT visitor) noexcept;
```

Каноническая операция — `fields(body)`: она возвращает `std::tuple<FieldType&...>` для lvalue, `std::tuple<const FieldType&...>` для const lvalue, `std::tuple<FieldType&&...>` для rvalue и `std::tuple<const FieldType&&...>` для const rvalue. Поля идут в порядке объявления. Пользователь может работать с результатом через `std::get`, `std::apply`, `std::tuple_size` и `std::tuple_element`. `FieldsTuple<Body>` даёт tuple объявленных типов (без ссылок и cv) для type-level кода; `FieldType<Index, Body>` — один элемент этого tuple. `getField<Index>(body)` — тонкая обёртка над `std::get<Index>(fields(body))`; при ошибке индекса её `static_assert` срабатывает раньше остальных последствий.

`forEachField` оставлен как удобный обход по compile-time индексам: он передаёт visitor’у `std::integral_constant<std::size_t, Index>` и больше не является центром архитектуры. Посетитель принимается по значению и вызывается как lvalue (rvalue-qualified `operator()` не поддерживается, как и в `std::for_each`).

### Разложение через tuple и макросы

`detail::fieldsImpl(BodyT&& body, std::integral_constant<std::size_t, N>)` для N = 0..64 делает structured binding `auto&& [field0, ...] = std::forward<BodyT>(body);` и возвращает `std::forward_as_tuple(detail::forwardField<BodyT>(field0), ...)`. `forwardField` сохраняет cv/ref-категорию родителя, поэтому tuple не копирует поля. `fields` сначала получает проверенное число N, затем вызывает соответствующую перегрузку `fieldsImpl`.

65 перегрузок не пишутся вручную: для N = 1..64 объявление генерируется внутренними макросами (`YAUTILS_REFLECT_FIELDS_IMPL(N, field0, ...)`). Список имён разворачивается `YAUTILS_REFLECT_FOR_EACH` (C++20 `__VA_OPT__` + отложенная рекурсия через `PARENS`/`EXPAND`) в `forwardField<BodyT>(field)` через запятую. Нулевая перегрузка написана явно. Все служебные макросы `#undef`-ятся после блока; блок помечен `clang-format off`, остальной файл форматируется как обычно. Тест с 64 полями защищает от рассинхронизации списка. Для этого нужен C++20-препроцессор с `__VA_OPT__`; CI использует cppcheck 2.23.0 (2.13 его не умел).

### Как считается число полей

`detail::canInitializeWithFields<BodyT, N>()` проверяет `requires { BodyT {((void)Indices, AnyValue {})...}; }` с `std::make_index_sequence<N>`; `AnyValue` неявно конвертируется в любой тип. Для обычного случая `fieldsCountSearch<BodyT, 0, 65>()` делает PFR-подобный бинарный поиск: `canInitializeWithFields<BodyT, 65>()` отдельно отвергает >64, а между известным `true` для 0 и `false` для 65 ищется максимум. Глубина инстанцирования — O(log N), а не O(N) как у линейного рекурсивного прототипа.

Если ноль аргументов не инициализирует агрегат (например, у поля нет конструктора по умолчанию), используется `fieldsCountLinear<BodyT, 1>()`: он сохраняет прежнее поведение и не сужает набор поддерживаемых агрегатов до value-initializable. Это редкий fallback; для обычных DTO работает бинарный поиск.

После подсчёта `detail::checkedFieldsCount<Body>()` проверяет `std::is_class_v`/`std::is_aggregate_v` и `detail::fieldsAreSupported<Body, count>()`. Если поиск вернул 0, дополнительно требуется `std::is_empty_v<Body>`: иначе непустой агрегат, первое поле которого отвергает `AnyValue`, молча выглядел бы пустым. Такой случай теперь диагностируется, а не возвращает 0. Последняя проверка требует, чтобы `detail::fieldsImpl<Body&>` со structured binding скомпилировался ровно для `count` полей (`FieldsBindable`) и чтобы tuple ссылок не содержал массивов (`FieldsTupleContainsArray`). Таким образом union, base-классы с собственными полями, direct-массивы (включая совпадающий flatten-счётчик), ссылки и bit-field отвергаются на этапе компиляции, а не дают правдоподобно неверное число полей. `FieldCountProbe` и visitor-выборщик удалены: проверка и разложение используют один и тот же `fieldsImpl`.

Известное ограничение: класс без собственных полей с единственным base может структурироваться через унаследованные поля и не гарантированно диагностируется; он вне контракта. Это записано в spec и README.

Альтернативы: Boost.PFR/Describe (внешняя зависимость, лишняя функциональность), `qlibs/reflect` целиком (тянет `source_location`, offset, enum, 64-полевые visit-overloads), ручные списки полей (не рефлексия). Выбран минимальный собственный слой; предыдущий visitor-centered прототип заменён, потому что `fields`-tuple композируется стандартными tuple-алгоритмами и проще для type-level кода.

### Offset, имена и `source_location` не нужны

Поле получается через `getField<Index>` или `std::get<Index>(fields(body))`, а не по offset. При построении будущей таблицы индекс попадает в сгенерированный тонкий handler/thunk; `FieldType` и `getField` дают типобезопасный доступ. Это избавляет от требования standard-layout и от compiler-trick `offset_of` из qlibs.

Имена не входят в текущий scope: для AVP-кодов используются числовые ключи, логирование отложено. Поэтому `source_location::function_name()` и разбор его формата не нужны — библиотека не зависит от реализации компилятора сильнее, чем structured bindings и aggregate initialization.

### Ограничение 64 поля

Верхняя граница 64 совпадает с 64-битным `seen_mask` в docs и с максимальным числом overload-специализаций. `checkedFieldsCount` отвергает >64 полей через `static_assert`, а `getField`/`FieldType` — индекс вне диапазона через `static_assert(Index < fieldsCount<Body>())`. Это compile-time ошибки, не runtime-проверки.

### Интеграция

Новая библиотека `libs/reflect`: `include/yautils/reflect.hpp`, `tests/reflect_tests.cpp`, `tests/compile_fail/*`, `tests/run_compile_fail.cmake`, `CMakeLists.txt`, README. В корневом `CMakeLists.txt` добавляется `cpp_utils_declare_library(reflect)`. CMake-цель получает `-fno-exceptions -fno-rtti` как `expected`; тесты запускаются через `cpp_utils_add_test`, install — через `cpp_utils_install`. Негативные compile-time случаи — отдельные `.cpp` в `tests/compile_fail`; CTest запускает `tests/run_compile_fail.cmake`, который требует и ненулевой результат компиляции, и наличие `static assertion failed` в диагностике.

### Тесты

Тесты пишутся до реализации (spec → test → code): `static_assert` для `fieldsCount`/`fields`/`FieldsTuple`/`FieldType`/категорий `getField`/`noexcept`; проверка ссылок `fields` на lvalue, const и rvalue; compile-time массив индексов из `forEachField`; runtime-проверка мутации через `fields` и `getField`; пустой агрегат; 64 поля (все индексы); граничные значения 1 и 3; тип без конструктора по умолчанию (fallback); типы-обёртки, `std::optional`, move-only, const/volatile поля. Отрицательные compile-time случаи (>64, неверный индекс, `FieldType` с неверным индексом, неагрегат, array/union/base/bit-field/reference/private) — отдельные файлы `tests/compile_fail`, проверяемые `run_compile_fail.cmake` (нулевой результат запрещён, ожидается `static assertion failed`).

## Risks / Trade-offs

- Aggregate probing требует, чтобы поля были инициализируемы через `AnyValue` (для наших обёрток это так). Экзотические формы с неоднозначной конвертацией отвергаются через `static_assert`/валидацию, но диагностика может содержать несколько ошибок инстанциации.
- 65 overload-специализаций раньше были огромным текстом; теперь объявления генерируются внутренними макросами. `__VA_OPT__`-рекурсия через `PARENS`/`EXPAND` требует аккуратности (и `#undef` после блока), поэтому тест с 64 полями и `clang-format off` для блока важны. cppcheck 2.13 не умеет `__VA_OPT__`; в CI закреплён cppcheck 2.23.0, собираемый из исходников.
- `fields(body)` возвращает tuple ссылок; его нельзя хранить дольше исходного объекта. Это документируется семантикой ссылочных элементов tuple и не создаёт владения.
- `FieldsTuple` типов (без cvref) и `fields` tuple ссылок — разные вещи; они названы по-разному и проверяются отдельными `static_assert`.
- Без имён диагностика ссылается на индексы; это осознанная плата за отсутствие `source_location`.
- Ограничение 64 и отсутствие base-классов могут когда-нибудь стать тесными; расширение потребует правки реализации и тестов, но публичный API это переживёт.
- Класс без собственных полей с единственным base неотличим надёжно от плоского агрегата в рамках C++20-приёма; такая форма вне контракта и не гарантированно диагностируется (см. `README.md`).
- Компиляция 65-overload шаблонов и tuple из 64 ссылок добавляет небольшой compile-time налог; это цена header-only подхода без внешних зависимостей.
