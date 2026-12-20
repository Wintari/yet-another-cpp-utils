# libs

Здесь будут под-библиотеки `cpp_utils`. Конкретные библиотеки появляются по мере отдельных решений; сейчас каталог пуст.

## Как добавить библиотеку `<name>`

1. Объяви её в `cmake/libraries.cmake`: `cpp_utils_declare_library(<name> [REQUIRES ...])`.
2. Создай `libs/<name>/CMakeLists.txt`:

   ```cmake
   cpp_utils_library(<name>)                 # по умолчанию INTERFACE (header-only)
   cpp_utils_add_test(<name> tests/<name>_tests.cpp)
   cpp_utils_install(<name>)
   ```

3. Заголовки — в `libs/<name>/include/cpp_utils/`.
4. Тесты — в `libs/<name>/tests/`.

`cpp_utils_library` создаёт `cpp_utils::<name>`, подключает `cxx_std_20`, include-пути и зависимости из `REQUIRES`. Для компилируемой библиотеки добавь `TYPE STATIC`/`SHARED` и `SOURCES ...`.
