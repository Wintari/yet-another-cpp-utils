# yet-another-cpp-utils

Небольшие header-only C++20-библиотеки для повседневных задач. Общая политика: C++20 concepts, без исключений и RTTI (`-fno-exceptions -fno-rtti`), все операции `noexcept`; нарушение предусловия ведёт к `std::terminate`.

## Библиотеки

| Библиотека | Что даёт | Заголовок |
|---|---|---|
| [`expected`](libs/expected/README.md) | `Expected<ValueT, ErrorT>`, `Expected<void, ErrorT>`, `Unexpected`; `map`, `mapError`, `andThen`, `orElse` | `<yautils/expected.hpp>` |
| [`reflect`](libs/reflect/README.md) | число полей, tuple ссылок, доступ по индексу, обход полей простого агрегата | `<yautils/reflect.hpp>` |
| [`staticHash`](libs/staticHash/README.md) | compile-time таблица `makeMap<entries>()` для беззнаковых ключей | `<yautils/staticHash/map.hpp>` |
| [`intrusiveContainers`](libs/intrusiveContainers/README.md) | интрузивные `List`, `Stack`, `Queue` без аллокаций | `<yautils/intrusiveContainers/list.hpp>` |
| [`intrusivePtr`](libs/intrusivePtr/README.md) | `Ptr<ValueT>`, `RefCounted<DerivedT>`, `make<ValueT>()` | `<yautils/intrusivePtr/ptr.hpp>` |
| [`allocators`](libs/allocators/README.md) | `BlockAllocator`, `Arena`, `BlockSource` | `<yautils/allocators/arena.hpp>` |

## Быстрый старт

```cmake
find_package(cpp_utils CONFIG REQUIRED)
target_link_libraries(app PRIVATE yautils::expected yautils::staticHash)
```

Библиотеки — отдельные цели: `yautils::expected`, `yautils::reflect`, `yautils::staticHash`, `yautils::intrusiveContainers`, `yautils::intrusivePtr`, `yautils::allocators`. `allocators` транзитивно подключает `intrusiveContainers` и `intrusivePtr`. Если проект подключён через `add_subdirectory`, используйте те же цели.

```cpp
#include <yautils/expected.hpp>

yautils::Expected<int, int> parse(bool ok)
{
    if (ok)
    {
        return 42;
    }
    return yautils::Expected<int, int>(yautils::unexpect, 7);
}

auto result = parse(true).map([](int value) { return value * 2; });
```

## Возможности

- header-only: нечего линковать, кроме целей-интерфейсов CMake;
- ограничения API выражены C++20 concepts;
- предсказуемая обработка ошибок без исключений: `Expected` возвращает значение или ошибку, аллокаторы — `nullptr`;
- `reflect` и `staticHash` работают на этапе компиляции, без RTTI и runtime-инициализации;
- интрузивные контейнеры и `Ptr` не выделяют память под элементы и control block;
- `BlockAllocator` и `Arena` поддерживают явное выравнивание и повторное использование памяти.

## Ограничения

- поддерживаются Clang и GCC; MSVC отдельно не проверялся;
- `expected` — упрощённая альтернатива `std::expected`: без сравнений, конверсий между `Expected` разных типов и `weak`-механизмов;
- `reflect` работает только с простыми агрегатами: без базовых классов, массивов, ссылок и bit-field;
- `staticHash` — только неизменяемая map с беззнаковыми ключами не шире 64 бит, максимум 1024 записи; худшая сложность поиска не O(1);
- интрузивные контейнеры и `Ptr` требуют внешней синхронизации; циклы и `weak_ptr` не поддерживаются;
- подробные ограничения каждой библиотеки — в её README.

## Конфигурация CMake

- `CPP_UTILS_WITH_<NAME>=OFF` — не собирать библиотеку; по умолчанию включены все. Зависимость может включить нужную библиотеку заново.
- `CPP_UTILS_REFLECT_MAX_FIELDS` — лимит полей `reflect`, по умолчанию 64; допустимо любое положительное целое.

## Checks

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
ctest --test-dir build --output-on-failure
python runClangFormat.py
python runClangTidy.py --build-dir build
python runCppcheck.py --build-dir build
```

`runClangTidy.py` берёт translation units из `compile_commands.json` и пропускает compile-fail/install-consumer пробы. `runCppcheck.py` требует `cppcheck` в PATH. CI дополнительно собирает проект с ASan+UBSan и запускает линтеры.

## Для разработчиков

- как добавить под-библиотеку — [`libs/README.md`](libs/README.md);
- настройки форматирования и статического анализа — `.clang-format`, `.clang-tidy`, `cppcheckProfile.json`.
