# staticHash

Compile-time неизменяемая map для беззнаковых целочисленных ключей: таблица строится при компиляции, runtime-инициализации и аллокаций нет.

```cpp
#include <yautils/staticHash/map.hpp>

#include <array>
#include <utility>

inline constexpr std::array entries {
    std::pair {0U, 500U},
    std::pair {1U, 100U},
    std::pair {4U, 400U},
};
inline constexpr auto table = yautils::staticHash::makeMap<entries>();

static_assert(table.find(0U) != nullptr and *table.find(0U) == 500U);
static_assert(table.find(5U) == nullptr);
```

## API

- `yautils::staticHash::makeMap<entries>()` — `consteval`-таблица; `entries` — `std::array<std::pair<KeyT, ValueT>, N>`;
- `find(KeyT)` — `const ValueT*` на значение из `entries` или `nullptr`;
- `yautils::staticHash::maxKeys == 1024`;
- `N=0` и `N=1` поддержаны; таблица non-copyable и non-movable.

## Возможности и ограничения

- ключи — беззнаковые целые не шире 64 бит, `bool` запрещён; ключ `0` допустим;
- `ValueT` — structural literal type; default-конструктор не требуется: таблица хранит только указатель на значение в template-argument object;
- дубликаты ключей, `N > maxKeys` и неподходящие ключи — ошибка компиляции;
- поиск всегда проверяет не больше `maxProbe` слотов; худшая сложность не O(1);
- нет строковых/enum-ключей, пользовательского hash/equality, insert/erase и итераторов;
- значение и время жизни: результат `find` действителен, пока жив объект `entries`.

## CMake

```cmake
target_link_libraries(app PRIVATE yautils::staticHash)
```
