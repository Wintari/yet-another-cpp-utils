# Proposal

## Why

Нужен минимальный compile-time слой рефлексии, чтобы будущие DTO-схемы (`BodySchema`, маски, таблицы полей) строились из объявленных полей `Body`, а не из ручных списков и индексов. Это фундамент для table-driven разбора Diameter DTO; в текущей поставке — только разложение агрегата на поля, без имён и метаданных AVP.

## What Changes

- Новая header-only библиотека `libs/reflect` с заголовком `include/yautils/reflect.hpp` в namespace `yautils::reflect`.
- Публичный минимум: `fieldsCount<Body>()`, `FieldsTuple<Body>`, `FieldType<Index, Body>`, `fields(body)`, `getField<Index>(body)`, `forEachField(body, visitor)` и `forEachFieldIndex<Body>(visitor)`.
- Поддержка только простых агрегатов (public non-static data members, без базовых классов) и не более `maxFields` полей (по умолчанию 64; CMake cache `CPP_UTILS_REFLECT_MAX_FIELDS`); `fields` отдаёт tuple ссылок, `getField` работает через compile-time индекс, а `forEachField(body, visitor)` — тонкая обёртка над `std::apply` без offset и без стирания типа.
- CMake при configure генерирует отдельный `yautils/detail/reflectFields.hpp` (без Python и без макросов); значение лимита передаётся в код define-ом, становится `inline constexpr std::size_t maxFields` и затем `#undef`-ится.
- Не входят имена/логирование (`memberName`, `typeName`, `enumName`), `source_location`, `offsetOf`/`sizeOf`/`alignOf`, enum-рефлексия, неагрегаты, codegen и интеграция с `expected`.
- Добавить библиотеку `reflect` в корневой `CMakeLists.txt`, её CMake-цель/тест/install-шаг, README и тесты; обновить README/libs README/AGENTS при необходимости.

## Capabilities

### New Capabilities

- `reflect`: минимальная compile-time рефлексия агрегата — количество полей, тип поля, доступ по индексу и обход полей.

### Modified Capabilities


## Impact

Затрагиваются `libs/reflect`, `CMakeLists.txt`, README/документация проекта и тесты; существующий API `expected` не меняется. Внешних зависимостей нет.
