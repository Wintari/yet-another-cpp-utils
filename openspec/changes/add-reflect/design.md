# Design

## Context

См. `proposal.md` — нужен минимальный compile-time слой для разложения DTO-агрегата на поля. Требования зафиксированы в `specs/reflect/spec.md`; они умышленно уже, чем у `qlibs/reflect`: только `fieldCount`, `FieldType`, `get` и `forEachField`, без имён, offset, enum-рефлексии и `source_location`.

В проекте уже есть header-only библиотека `expected` и CMake-хелперы; новая библиотека должна следовать тем же правилам: C++20, namespace `yautils`, camelCase/CamelCase без snake_case, только `and`/`or`/`not`, `noexcept`, сборка с `-fno-exceptions`.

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
constexpr void forEachField(VisitorT&& visitor) noexcept;
```

`forEachField` передаёт посетителю `std::integral_constant<std::size_t, Index>` — индекс доступен и как значение, и как compile-time константа. `fieldCount` и `forEachField` работают с типом `Body` (а не с объектом); `get` — с объектом и сохраняет его cv/ref-категорию. `FieldType` убирает cvref у типа поля; поля DTO и так не const/ref.

### Как считается число полей

Для простого агрегата число полей определяется aggregate initialization probing: `detail::any` умеет неявно конвертироваться в любой тип, а рекурсивный `requires { T{ArgsT{}...}; }` и `requires { T{ArgsT{}..., any{}}; }` ищет максимальное число инициализаторов. Этот подход не требует имён, `source_location`, PFR или рефлексии компилятора.

В отличие от `qlibs/reflect`, base-классы не поддерживаются: по контракту `Body` — простой агрегат. Поэтому не нужна ветка с `any_except_base_of`.

Альтернативы: Boost.PFR/Describe (внешняя зависимость, лишняя функциональность), `qlibs/reflect` целиком (тянет `source_location`, offset, enum, 64-полевые visit-overloads), ручные списки полей (не рефлексия). Выбран минимальный собственный слой.

### Доступ по индексу

`get<Index>` реализуется через structured bindings для фиксированного числа полей: для `Index` от 0 до 63 есть специализация `detail::FieldAccess<Index>`, которая делает `auto&& [field0, ...] = std::forward<BodyT>(body);` и возвращает нужную привязку с сохранением категории (`std::forward<decltype(field)>`). Это тот же механизм structured bindings, что использует `qlibs/reflect`, но без `visit`-диспетчера и без имён.

`forEachField` использует `std::make_index_sequence<fieldCount<BodyT>()>` и fold expression поверх visitor; это compile-time обход без runtime-счётчика.

### Offset, имена и `source_location` не нужны

Поле получается через `get<Index>`, а не по offset. При построении будущей таблицы индекс попадает в сгенерированный тонкий handler/thunk; `FieldType` и `get` дают типобезопасный доступ. Это избавляет от требования standard-layout и от compiler-trick `offset_of` из qlibs.

Имена не входят в текущий scope: для AVP-кодов используются числовые ключи, логирование отложено. Поэтому `source_location::function_name()` и разбор его формата не нужны — библиотека не зависит от реализации компилятора сильнее, чем structured bindings и aggregate initialization.

### Ограничение 64 поля

Верхняя граница 64 совпадает с 64-битным `seen_mask` в docs и с максимальным числом overload-специализаций. `fieldCount` должен отвергать >64 полей через `static_assert` (публичные функции проверяют `fieldCount<Body>() <= 64`), а индекс — через `static_assert(Index < fieldCount<Body>())`. Это compile-time ошибки, не runtime-проверки.

### Интеграция

Новая библиотека `libs/reflect`: `include/yautils/reflect.hpp`, `tests/reflect_tests.cpp`, `CMakeLists.txt`, README. В корневом `CMakeLists.txt` добавляется `cpp_utils_declare_library(reflect)`. CMake-цель получает `-fno-exceptions` как `expected`; тесты запускаются через `cpp_utils_add_test`, install — через `cpp_utils_install`.

### Тесты

Тесты пишутся до реализации (spec → test → code): `static_assert` для `fieldCount`/`FieldType`/категорий `get`/`noexcept`, compile-time массив индексов из `forEachField`, runtime-проверка мутации через `get`, const/rvalue-случаи, пустой агрегат, 64 поля и граничные типы-обёртки. Отрицательные compile-time случаи (>64, неверный индекс) фиксируются в спеке и, где возможно, отдельными compile-time концептами.

## Risks / Trade-offs

- Aggregate probing требует, чтобы поля были инициализируемы через `any` (для наших обёрток это так). Экзотические поля (C-массивы, поля с неоднозначной конвертацией) могут не поддерживаться — это вне контракта.
- 64 overload-специализаций — много текста; они генерируются детерминированно, а тест с 64 полями защищает от рассинхронизации.
- Без имён диагностика ссылается на индексы; это осознанная плата за отсутствие `source_location`.
- Ограничение 64 и отсутствие base-классов могут когда-нибудь стать тесными; расширение потребует правки реализации и тестов, но публичный API это переживёт.
- Компиляция 64-overload шаблонов добавляет небольшой compile-time налог; это цена header-only подхода без внешних зависимостей.
