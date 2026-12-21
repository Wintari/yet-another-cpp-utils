# libs

Под-библиотеки `cpp_utils` в namespace `yautils`. Сейчас есть `expected/` и `reflect/`.

## Как добавить библиотеку `<name>`

1. Объяви её в корневом `CMakeLists.txt`: `cpp_utils_declare_library(<name> [REQUIRES ...])`.
2. Создай `libs/<name>/CMakeLists.txt`:

   ```cmake
   cpp_utils_library(<name>)                 # по умолчанию INTERFACE (header-only)
   cpp_utils_add_test(<name> tests/<name>Tests.cpp)
   cpp_utils_install(<name>)
   ```

3. Заголовки — в `libs/<name>/include/yautils/`.
4. Тесты — в `libs/<name>/tests/`.

`cpp_utils_library` создаёт `cpp_utils::<name>`, подключает `cxx_std_20`, include-пути и зависимости из `REQUIRES`. Для компилируемой библиотеки добавь `TYPE STATIC`/`SHARED` и `SOURCES ...`.

Имена в коде: camelCase для функций, переменных, файлов и папок; CamelCase для типов; snake_case запрещён; шаблонные параметры — значащие (`ValueT`, `ErrorT`, не `T`/`E`). Логические операторы — `and`, `or`, `not`; `&&` только для rvalue-ссылок. Исключения и RTTI запрещены: API должен быть noexcept; добавляй `-fno-exceptions -fno-rtti` через INTERFACE target, как у `expected`.
