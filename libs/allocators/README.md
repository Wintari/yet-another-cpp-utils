# allocators

Блочный и bump-аллокатор с явным выравниванием и повторным использованием памяти. Публичные имена — `yautils::allocators::*`.

```cpp
#include <yautils/allocators/arena.hpp>
#include <yautils/allocators/blockAllocator.hpp>

yautils::allocators::BlockAllocator<256, 16, 2> source;
auto arena = yautils::allocators::makeArena(source);
if (arena)
{
    void* bytes = arena->allocate(16, 16);
}
```

## BlockAllocator

- `BlockAllocator<blockBytes, alignment, blocksPerChunk>`: `blockSize()`, `blockAlignment()`, `allocateBlock()`, `releaseBlock(void*)`;
- `blockBytes` должен вмещать служебную ссылку списка (сейчас минимум — `sizeof(void*)`); `alignment` — степень двойки не меньше выравнивания ссылки;
- блоки берутся из чанка одним aligned `new`; свободные блоки образуют LIFO-стек; `releaseBlock(nullptr)` — no-op;
- при отказе аллокации `allocateBlock()` возвращает `nullptr`; аллокатор нельзя копировать/перемещать.

## Arena

- `Arena` — нетемплейный класс, создаётся только через `makeArena(source)` или `makeArena()`;
- `allocate(size, alignment)` возвращает выровненный сырой участок или `nullptr`; нулевой размер не расходует память;
- `create<ValueT>(args...)`, `createArray<ValueT>(count)`, `reset()`;
- `BlockSource` — concept для источника блоков (`blockSize`, `blockAlignment`, `allocateBlock`, `releaseBlock`);
- `defaultArenaBlockSize == 4096`; арена заметает объект в первом блоке и не использует вспомогательных аллокаций;
- `reset()` возвращает все блоки, кроме первого, и восстанавливает bump-позицию; старые указатели становятся недействительны.

## Ограничения

- выравнивание в `Arena::allocate` — ненулевая степень двойки; иначе `std::terminate`;
- арена не вызывает деструкторы размещённых объектов — это ответственность вызывающего;
- пользовательский источник должен пережить арену; геометрия источника должна быть стабильной;
- аллокаторы не потокобезопасны; `Arena` управляется `intrusive::Ptr`.

## CMake

```cmake
target_link_libraries(app PRIVATE yautils::allocators)
```

Цель `yautils::allocators` транзитивно подключает `yautils::intrusiveContainers` и `yautils::intrusivePtr`.
