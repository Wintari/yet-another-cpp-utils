# intrusivePtr

Интрузивный умный указатель с атомарным счётчиком внутри объекта: без control block и отдельных аллокаций.

```cpp
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

struct Node final : yautils::intrusive::RefCounted<Node> { int value; };

auto node = yautils::intrusive::make<Node>(42);
auto copy = node;
node.reset();
```

## API

- `Ptr<ValueT>` — владеющий указатель: `get`, `operator*`, `operator->`, `operator bool`, `reset`, `swap`, конверсии `Ptr<Derived>` → `Ptr<Base>`;
- `RefCounted<DerivedT, DeleterT = std::default_delete<DerivedT>>` — CRTP-база с атомарным счётчиком и `addRef()`/`release()`;
- `make<ValueT>(arguments...)` — размещение объекта через `new (std::nothrow)`; при отказе возвращается пустой `Ptr`.

## Возможности и ограничения

- тип должен предоставить публичные `noexcept` `addRef()`, `release()` и доступный `noexcept` деструктор;
- `DerivedT` для `RefCounted` должен быть `final` либо иметь виртуальный деструктор;
- счётчик атомарен; операции с самим объектом и синхронизация — на вызывающем коде;
- циклы и `weak_ptr` не поддерживаются;
- `Ptr` на пустом значении при разыменовании вызывает `std::terminate`;
- удаление — через `delete`; `RefCounted` умеет хранить пользовательский deleter (stateful, nothrow-вызываемый).

## CMake

```cmake
target_link_libraries(app PRIVATE yautils::intrusivePtr)
```
