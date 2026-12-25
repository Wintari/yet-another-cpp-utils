# libs

Под-библиотеки `cpp_utils` в namespace `yautils`. Сейчас есть `expected/`, `reflect/`, `staticHash/`, `intrusiveContainers/`, `intrusivePtr/` и `allocators/`.

## Как добавить библиотеку `<name>`

1. Объяви её в корневом `CMakeLists.txt`: `cpp_utils_declare_library(<name> [REQUIRES ...])`.
2. Создай `libs/<name>/CMakeLists.txt`:

   ```cmake
   cpp_utils_library(<name>)                 # по умолчанию INTERFACE (header-only)
   cpp_utils_add_test(<name> tests/<name>Tests.cpp)
   cpp_utils_install(<name>)
   ```

3. Заголовки — в `libs/<name>/include/yautils/<name>/` (отдельный header на сущность). Публичные имена — в namespace библиотеки; `intrusiveContainers` и `intrusivePtr` делят `yautils::intrusive`, `allocators` использует `yautils::allocators`.
4. Тесты — в `libs/<name>/tests/`.

`cpp_utils_library` создаёт `cpp_utils::<name>`, подключает `cxx_std_20`, include-пути, зависимости из `REQUIRES` и для Clang/GNU добавляет `-fno-exceptions -fno-rtti`. Имя `<name>` может быть camelCase, например `staticHash`; оно же задаёт путь `libs/<name>`. Для компилируемой библиотеки добавь `TYPE STATIC`/`SHARED` и `SOURCES ...`.

Подключение заголовков проекта — через угловые скобки: `#include <yautils/...>`. Имена в коде: camelCase для функций, переменных, файлов и папок; CamelCase для типов; snake_case запрещён; шаблонные параметры типов — значащие CamelCase (`ValueT`, `ErrorT`, не `T`/`E`), value-параметры шаблонов — camelCase (`slotsCount`, `hashMultiplier`, `maxProbe`). Логические операторы — `and`, `or`, `not`; `&&` только для rvalue-ссылок. Исключения и RTTI запрещены: API должен быть noexcept; флаги `-fno-exceptions -fno-rtti` уже выставляет `cpp_utils_library`.
