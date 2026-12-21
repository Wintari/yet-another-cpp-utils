# Design

## Context

См. `proposal.md` — нужен минимальный compile-time слой для разложения DTO-агрегата на поля. Требования зафиксированы в `specs/reflect/spec.md`; они умышленно уже, чем у `qlibs/reflect`: только `fieldsCount`, `FieldType`, `FieldsTuple`, `fields`, `getField`, `forEachField` и `forEachFieldIndex`, без имён, offset, enum-рефлексии и `source_location`.

В проекте уже есть header-only библиотека `expected` и CMake-хелперы; новая библиотека должна следовать тем же правилам: C++20, namespace `yautils`, camelCase/CamelCase без snake_case, только `and`/`or`/`not`, `noexcept`, сборка с `-fno-exceptions` и `-fno-rtti`.

## Goals / Non-Goals

**Goals:**

- Дать compile-time разложение простого агрегата `Body` в tuple ссылок на поля: целочисленный тип-индекс, тип поля, доступ и обход.
- Обеспечить работу до настраиваемого `maxFields` (по умолчанию 64) и понятную compile-time диагностику за пределами контракта.
- Оставить API маленьким и независимым: без runtime-хранилища, без RTTI, без `source_location`, без внешних зависимостей.

**Non-Goals:**

- Имена полей, `typeName`, `enumName`, `hasMemberName`, `indexOf<"name">`.
- `offsetOf`, `sizeOf`, `alignOf`, указатели на поля и арифметика по байтам.
- Неагрегаты, base-классы, private/protected поля, ссылочные/массивные поля, >`maxFields` полей.
- Codegen DTO, интеграция с parser/Diameter, MPHF и `expected`.

## Decisions

### Публичный API

В `yautils::reflect` объявляются:

```cpp
inline constexpr std::size_t maxFields;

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
constexpr decltype(auto) forEachField(BodyT&& body, VisitorT&& visitor) noexcept;

template <class BodyT, class VisitorT>
constexpr void forEachFieldIndex(VisitorT visitor) noexcept;
```

Каноническая операция — `fields(body)`: она возвращает `std::tuple<FieldType&...>` для lvalue, `std::tuple<const FieldType&...>` для const lvalue, `std::tuple<FieldType&&...>` для rvalue и `std::tuple<const FieldType&&...>` для const rvalue. Поля идут в порядке объявления. Пользователь может работать с результатом через `std::get`, `std::apply`, `std::tuple_size` и `std::tuple_element`. `FieldsTuple<Body>` даёт tuple объявленных типов (без ссылок и cv) для type-level кода; `FieldType<Index, Body>` — один элемент этого tuple. `getField<Index>(body)` — тонкая обёртка над `std::get<Index>(fields(body))`; при ошибке индекса её `static_assert` срабатывает раньше остальных последствий.

`forEachField(body, visitor)` — тонкая обёртка над `std::apply(std::forward<VisitorT>(visitor), fields(std::forward<BodyT>(body)))`: visitor получает все ссылки на поля одним вызовом в порядке объявления, результат visitor’а возвращается. Категории cvref сохраняются; для пустого агрегата visitor вызывается один раз с нулём аргументов.

`forEachFieldIndex<Body>(visitor)` — type-level вариант без объекта: visitor вызывается по одному разу на каждый индекс в порядке объявления и получает `std::integral_constant<std::size_t, Index>`; функция возвращает `void`, visitor передаётся по значению и вызывается как lvalue. Основной use-case — compile-time метаданные и таблицы по `FieldType<Index, Body>`, когда есть только тип. Это прежний index-based `forEachField` под явным именем; обход самих полей делается через `forEachField` или `std::apply`.

### Разложение через tuple и генерация

`detail::fieldsImpl(BodyT&& body, std::integral_constant<std::size_t, N>)` для N = 0..maxFields делает structured binding `auto&& [field0, ...] = std::forward<BodyT>(body);` и возвращает `std::forward_as_tuple(detail::forwardField<BodyT>(field0), ...)`. `forwardField` сохраняет cv/ref-категорию родителя, поэтому tuple не копирует поля. `fields` сначала получает проверенное число N, затем вызывает соответствующую перегрузку `fieldsImpl`.

Перегрузки не пишутся вручную и не генерируются макросами: CMake при configure запускает `libs/reflect/cmake/generateFields.cmake` через `cmake -P`. Скрипт только на CMake (без Python) собирает C++-текст для N = 0..`CPP_UTILS_REFLECT_MAX_FIELDS` в `${CMAKE_CURRENT_BINARY_DIR}/generated/include/yautils/detail/reflectFields.hpp`. Файл self-contained: сам включает нужные стандартные заголовки, открывает namespace `yautils::reflect::detail` и объявляет `forwardField` (определение — в `reflect.hpp`). Из `reflect.hpp` он подключается в самом верху абсолютным include-путём от корня include-директорий — `#include <yautils/detail/reflectFields.hpp>` — входит в build-interface include path цели и устанавливается в `${CMAKE_INSTALL_INCLUDEDIR}/yautils/detail`. Генератор не перезаписывает файл, если содержимое не изменилось; `clang-format off` относится только к сгенерированному файлу.

`CPP_UTILS_REFLECT_MAX_FIELDS` — cache-переменная (STRING, по умолчанию 64, проверяется как положительное целое). Её значение цель передаёт как интерфейсный compile definition `YAUTILS_REFLECT_MAX_FIELDS=<value>`. В `reflect.hpp` после проверки наличия define объявляется `inline constexpr std::size_t maxFields = YAUTILS_REFLECT_MAX_FIELDS;`, после чего define `#undef`-ится. Без CMake-цели заголовок не компилируется: нужны её include path и define. Прежняя макро-схема `__VA_OPT__`/`PARENS` и её ограничение cppcheck 2.13 удалены.

### Как считается число полей

`detail::canInitializeWithFields<BodyT, N>()` проверяет `requires { BodyT {((void)Indices, AnyValue {})...}; }` с `std::make_index_sequence<N>`; `AnyValue` неявно конвертируется в любой тип. Для обычного случая `fieldsCountSearch<BodyT, 0, maxFields + 1>()` делает PFR-подобный бинарный поиск: `canInitializeWithFields<BodyT, maxFields + 1>()` отдельно отвергает превышение лимита, а между известным `true` для 0 и `false` для `maxFields + 1` ищется максимум. Глубина инстанцирования — O(log N), а не O(N) как у линейного рекурсивного прототипа.

Если ноль аргументов не инициализирует агрегат (например, у поля нет конструктора по умолчанию), используется `fieldsCountLinear<BodyT, 1>()`: он сохраняет прежнее поведение и не сужает набор поддерживаемых агрегатов до value-initializable. Это редкий fallback; для обычных DTO работает бинарный поиск.

Проверки выполняются прямо в `fieldsCount<Body>()`: `std::is_class_v`/`std::is_aggregate_v`, лимит и `detail::fieldsAreSupported<Body, count>()`. Если поиск вернул 0, дополнительно требуется `std::is_empty_v<Body>`: иначе непустой агрегат, первое поле которого отвергает `AnyValue`, молча выглядел бы пустым. Такой случай теперь диагностируется, а не возвращает 0. Последняя проверка требует, чтобы `detail::fieldsImpl<Body&>` со structured binding скомпилировался ровно для `count` полей (`requires`-проверка прямо в `fieldsAreSupported`) и чтобы tuple ссылок не содержал массивов (`detail::fieldsTupleContainsArray<FieldsT>`). Таким образом union, base-классы с собственными полями, direct-массивы (включая совпадающий flatten-счётчик), ссылки и bit-field отвергаются на этапе компиляции, а не дают правдоподобно неверное число полей. `FieldCountProbe` и visitor-выборщик удалены: проверка и разложение используют один и тот же `fieldsImpl`.

Известное ограничение: класс без собственных полей с единственным base может структурироваться через унаследованные поля и не гарантированно диагностируется; он вне контракта. Это записано в spec и README.

Альтернативы: Boost.PFR/Describe (внешняя зависимость, лишняя функциональность), `qlibs/reflect` целиком (тянет `source_location`, offset, enum, 64-полевые visit-overloads), ручные списки полей (не рефлексия). Выбран минимальный собственный слой; предыдущий visitor-centered прототип заменён, потому что `fields`-tuple композируется стандартными tuple-алгоритмами и проще для type-level кода.

### Offset, имена и `source_location` не нужны

Поле получается через `getField<Index>` или `std::get<Index>(fields(body))`, а не по offset. При построении будущей таблицы индекс попадает в сгенерированный тонкий handler/thunk; `FieldType` и `getField` дают типобезопасный доступ. Это избавляет от требования standard-layout и от compiler-trick `offset_of` из qlibs.

Имена не входят в текущий scope: для AVP-кодов используются числовые ключи, логирование отложено. Поэтому `source_location::function_name()` и разбор его формата не нужны — библиотека не зависит от реализации компилятора сильнее, чем structured bindings и aggregate initialization.

### Настраиваемый лимит полей

`CPP_UTILS_REFLECT_MAX_FIELDS` задаёт максимум полей (по умолчанию 64; это значение совпадает с 64-битным `seen_mask` в docs). CMake принимает только положительное целое и генерирует перегрузки 0..`maxFields`. `fieldsCount` отвергает `count > maxFields` через `static_assert`, а `getField`/`FieldType` — индекс вне диапазона через `static_assert(Index < fieldsCount<Body>())`. Это compile-time ошибки, не runtime-проверки. Значение можно менять при configure; штатный тестовый набор и CI рассчитаны на default 64, для нестандартного лимита нужен отдельный smoke (например, `BUILD_TESTING=OFF` и небольшой клиент).

### Интеграция

Новая библиотека `libs/reflect`: `include/yautils/reflect.hpp`, `cmake/generateFields.cmake`, `tests/reflectTests.cpp`, `tests/compileFail/*`, `tests/runCompileFail.cmake`, `CMakeLists.txt`, README. CMake при configure генерирует `${CMAKE_CURRENT_BINARY_DIR}/generated/include/yautils/detail/reflectFields.hpp` и устанавливает его. В корневом `CMakeLists.txt` добавляется `cpp_utils_declare_library(reflect)`. CMake-цель получает `-fno-exceptions -fno-rtti` как `expected`; тесты запускаются через `cpp_utils_add_test`, install — через `cpp_utils_install`. Негативные compile-time случаи — отдельные `.cpp` в `tests/compileFail`; CTest запускает `tests/runCompileFail.cmake`, который требует и ненулевой результат компиляции, и наличие `static assertion failed` в диагностике.

### Тесты

Тесты пишутся до реализации (spec → test → code): `static_assert` для `fieldsCount`/`fields`/`FieldsTuple`/`FieldType`/категорий `getField`/`noexcept`; проверка ссылок `fields` на lvalue, const и rvalue; compile-time обход полей через `forEachField` (порядок, мутация, возврат visitor’а) и индексов через `forEachFieldIndex` (порядок, пустой агрегат); runtime-проверка мутации через `fields` и `getField`; пустой агрегат; `maxFields` (64 по умолчанию, все индексы); граничные значения 1 и 3; тип без конструктора по умолчанию (fallback); типы-обёртки, `std::optional`, move-only, const/volatile поля. Отрицательные compile-time случаи (>maxFields, неверный индекс, `FieldType` с неверным индексом, неагрегат, array/union/base/bit-field/reference/private) — отдельные файлы `tests/compileFail`, проверяемые `runCompileFail.cmake` (нулевой результат запрещён, ожидается `static assertion failed`).

## Risks / Trade-offs

- Aggregate probing требует, чтобы поля были инициализируемы через `AnyValue` (для наших обёрток это так). Экзотические формы с неоднозначной конвертацией отвергаются через `static_assert`/валидацию, но диагностика может содержать несколько ошибок инстанциации.
- 65 overload-специализаций раньше были огромным текстом; теперь их генерирует CMake в build-директории. Источник истины — `generateFields.cmake`, зарегистрированный в `CMAKE_CONFIGURE_DEPENDS` (правка перезапускает configure); generated header не коммитится и помечен `clang-format off`. Тест с 64 полями защищает от рассинхронизации.
- `fields(body)` возвращает tuple ссылок; его нельзя хранить дольше исходного объекта. Это документируется семантикой ссылочных элементов tuple и не создаёт владения.
- `FieldsTuple` типов (без cvref) и `fields` tuple ссылок — разные вещи; они названы по-разному и проверяются отдельными `static_assert`.
- Без имён диагностика ссылается на индексы; это осознанная плата за отсутствие `source_location`.
- Отсутствие base-классов и лимит по умолчанию 64 могут когда-нибудь стать тесными; лимит уже настраивается, расширение остального потребует правки реализации и тестов.
- Класс без собственных полей с единственным base неотличим надёжно от плоского агрегата в рамках C++20-приёма; такая форма вне контракта и не гарантированно диагностируется (см. `README.md`).
- Компиляция `maxFields` overload-специализаций и tuple ссылок добавляет небольшой compile-time налог; увеличение лимита его увеличивает. Это цена header-only подхода без внешних зависимостей.
