# Design

## Context

См. `proposal.md` — нужен минимальный compile-time слой для разложения DTO-агрегата на поля. Требования зафиксированы в `specs/reflect/spec.md`; они умышленно уже, чем у `qlibs/reflect`: только `fieldCount`, `FieldType`, `get` и `forEachField`, без имён, offset, enum-рефлексии и `source_location`.

В проекте уже есть header-only библиотека `expected` и CMake-хелперы; новая библиотека должна следовать тем же правилам: C++20, namespace `yautils`, camelCase/CamelCase без snake_case, только `and`/`or`/`not`, `noexcept`, сборка с `-fno-exceptions` и `-fno-rtti`.

## Goals / Non-Goals

**Goals:**

- Дать compile-time разложение простого агрегата `Body` в поля: количество, тип, ссылка по индексу, обход индексов.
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
[[nodiscard]] consteval std::size_t fieldCount() noexcept;

template <std::size_t Index, class BodyT>
using FieldType = std::remove_cvref_t<decltype(get<Index>(std::declval<BodyT&>()))>;

template <std::size_t Index, class BodyT>
[[nodiscard]] constexpr decltype(auto) get(BodyT&& body) noexcept;

template <class BodyT, class VisitorT>
constexpr void forEachField(VisitorT visitor) noexcept;
```

`forEachField` принимает посетителя по значению и передаёт ему `std::integral_constant<std::size_t, Index>` — индекс доступен и как значение, и как compile-time константа; visitor вызывается как lvalue (rvalue-qualified `operator()` не поддерживается, как и в `std::for_each`). `fieldCount` и `forEachField` работают с типом `Body` (а не с объектом); `get` — с объектом и сохраняет его cv/ref-категорию. `FieldType` убирает cvref у типа поля; поля DTO и так не const/ref.

### Как считается число полей

Для простого агрегата число полей определяется aggregate initialization probing: `detail::AnyValue` умеет неявно конвертироваться в любой тип, а рекурсивный `requires { T{ArgsT{}...}; }` и `requires { T{ArgsT{}..., AnyValue{}}; }` ищет максимальное число инициализаторов. Рекурсия ограничена 64 аргументами; если тип не удаётся инициализировать (например, из-за ссылочного поля), срабатывает `static_assert`, а не бесконечная инстанциация. Этот подход не требует имён, `source_location`, PFR или рефлексии компилятора.

В отличие от `qlibs/reflect`, base-классы не поддерживаются. После подсчёта `fieldCount` проверяет `detail::FieldsBindable<Body, count>`: `detail::visitFields` со structured bindings должен связать ровно `count` полей. Тем самым union, base-классы с собственными полями, direct-массивы, ссылки и bit-field отвергаются на этапе компиляции, а не дают правдоподобно неверное число полей. Дополнительно `fieldCount` требует `std::is_class_v<Body>`, а `FieldCountProbe` отвергает direct-массивы, даже если flatten-счётчик совпал с числом полей. Известное ограничение: класс без собственных полей с единственным base может структурироваться через унаследованные поля и не гарантированно диагностируется; он вне контракта.

Альтернативы: Boost.PFR/Describe (внешняя зависимость, лишняя функциональность), `qlibs/reflect` целиком (тянет `source_location`, offset, enum, 64-полевые visit-overloads), ручные списки полей (не рефлексия). Выбран минимальный собственный слой.

### Доступ по индексу

Число полей `N` выбирает одну из 65 перегрузок `detail::visitFields` (0..64) со structured binding `auto&& [field0, ...] = std::forward<BodyT>(body);`. `get<Index>` передаёт туда `detail::FieldSelector<Index>`; `visitFields` пробрасывает поля через `detail::forwardField<BodyT>`, сохраняя cv/ref-категорию родителя, а `FieldSelector<Index>` получает нужное поле через `std::get<Index>(std::forward_as_tuple(...))`. Отдельных специализаций на каждую пару `(Index, N)` нет — только по `N`.

`forEachField` использует `std::make_index_sequence<fieldCount<BodyT>()>` и fold expression поверх visitor; это compile-time обход без runtime-счётчика. Посетитель передаётся по значению и вызывается как lvalue.

### Offset, имена и `source_location` не нужны

Поле получается через `get<Index>`, а не по offset. При построении будущей таблицы индекс попадает в сгенерированный тонкий handler/thunk; `FieldType` и `get` дают типобезопасный доступ. Это избавляет от требования standard-layout и от compiler-trick `offset_of` из qlibs.

Имена не входят в текущий scope: для AVP-кодов используются числовые ключи, логирование отложено. Поэтому `source_location::function_name()` и разбор его формата не нужны — библиотека не зависит от реализации компилятора сильнее, чем structured bindings и aggregate initialization.

### Ограничение 64 поля

Верхняя граница 64 совпадает с 64-битным `seen_mask` в docs и с максимальным числом overload-специализаций. `fieldCount` должен отвергать >64 полей через `static_assert` (публичные функции проверяют `fieldCount<Body>() <= 64`), а индекс — через `static_assert(Index < fieldCount<Body>())`. Это compile-time ошибки, не runtime-проверки.

### Интеграция

Новая библиотека `libs/reflect`: `include/yautils/reflect.hpp`, `tests/reflect_tests.cpp`, `tests/compile_fail/*`, `tests/run_compile_fail.cmake`, `CMakeLists.txt`, README. В корневом `CMakeLists.txt` добавляется `cpp_utils_declare_library(reflect)`. CMake-цель получает `-fno-exceptions -fno-rtti` как `expected`; тесты запускаются через `cpp_utils_add_test`, install — через `cpp_utils_install`. Негативные compile-time случаи — отдельные `.cpp` в `tests/compile_fail`; CTest запускает `tests/run_compile_fail.cmake`, который требует и ненулевой результат компиляции, и наличие `static assertion failed` в диагностике.

### Тесты

Тесты пишутся до реализации (spec → test → code): `static_assert` для `fieldCount`/`FieldType`/категорий `get`/`noexcept`, compile-time массив индексов из `forEachField`, runtime-проверка мутации через `get`, const/rvalue-случаи, пустой агрегат, 64 поля (все индексы), типы-обёртки, `std::optional`, move-only, const/volatile поля и граничные типы. Отрицательные compile-time случаи (>64, неверный индекс, `FieldType` с неверным индексом, неагрегат, array/union/base/bit-field/reference/private) — отдельные файлы `tests/compile_fail`, проверяемые `run_compile_fail.cmake` (нулевой результат запрещён, ожидается `static assertion failed`).

## Risks / Trade-offs

- Aggregate probing требует, чтобы поля были инициализируемы через `AnyValue` (для наших обёрток это так). Экзотические формы с неоднозначной конвертацией отвергаются через `static_assert`/валидацию, но диагностика может содержать несколько ошибок инстанциации.
- 64 overload-специализаций — много текста; они генерируются детерминированно, а тест с 64 полями защищает от рассинхронизации.
- Без имён диагностика ссылается на индексы; это осознанная плата за отсутствие `source_location`.
- Ограничение 64 и отсутствие base-классов могут когда-нибудь стать тесными; расширение потребует правки реализации и тестов, но публичный API это переживёт.
- Класс без собственных полей с единственным base неотличим надёжно от плоского агрегата в рамках C++20-приёма; такая форма вне контракта и не гарантированно диагностируется (см. `README.md`).
- Компиляция 64-overload шаблонов добавляет небольшой compile-time налог; это цена header-only подхода без внешних зависимостей.
