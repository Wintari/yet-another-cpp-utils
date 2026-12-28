# libs

Под-библиотеки `yautils` в `libs/<name>/`.

## Как добавить библиотеку `<name>`

1. В корневом `CMakeLists.txt` вызови `cpp_utils_declare_library(<name> [REQUIRES ...])`. Появится опция `CPP_UTILS_WITH_<NAME>` (по умолчанию ON) и цель `yautils::<name>`.
2. В `libs/<name>/CMakeLists.txt`: `cpp_utils_library(<name>)`, `cpp_utils_add_test(<name> <source>.cpp ...)` (источники относительно `tests/<name>/`), `cpp_utils_install(<name>)`.
3. Заголовки — в `libs/<name>/yautils/<name>/`, тесты — в `tests/<name>/`.

`cpp_utils_library` создаёт INTERFACE-цель `cpp_utils_<name>` с алиасом `yautils::<name>`, включает C++20, пути include, `REQUIRES`-зависимости и для Clang/GNU `-fno-exceptions -fno-rtti`. Для компилируемой библиотеки укажи `TYPE STATIC`/`SHARED` и `SOURCES ...`.

`cpp_utils_resolve()` подключает только включённые подпапки, автодобавляет требуемые зависимости и проверяет циклы. `cpp_utils_install` добавляет цель в общий экспорт пакета `cpp_utils`.

Правила имён и оформления: заголовки — `<yautils/...>`, `camelCase` для функций/переменных, `CamelCase` для типов, `and`/`or`/`not`, значимые имена шаблонных параметров; исключения и RTTI запрещены.
