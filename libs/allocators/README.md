# allocators

Блочный и bump-аллокатор с явным выравниванием и повторным использованием памяти. Публичные имена — `yautils::allocators::*`.

```cpp
#include <yautils/allocators/arena.hpp>
#include <yautils/allocators/blockAllocator.hpp>

yautils::allocators::BlockAllocator<256, 16, 2> source;
auto arena = yautils::allocators::Arena::create(source);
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

- `Arena` — нетемплейный класс, создаётся только через `Arena::create(source)` или `Arena::create()`;
- `allocate(size, alignment)` возвращает выровненный сырой участок или `nullptr`; нулевой размер не расходует память;
- `create<ValueT>(args...)`, `createArray<ValueT>(count)`, `reset()`;
- `BlockSource` — concept для источника блоков (`blockSize`, `blockAlignment`, `allocateBlock`, `releaseBlock`); источник предпочтительный, но не жёсткий лимит памяти: его `allocateBlock()` может вернуть `nullptr` — тогда `Arena` использует heap-fallback;
- `defaultArenaBlockSize == 4096`; служебный заголовок блока входит в `blockSize()` и расходуется до полезной области; арена заметает объект в первом блоке; пока запросы помещаются в обычный блок и источник их даёт, вспомогательных аллокаций нет;
- запрос, который не помещается в свежий обычный блок с учётом alignment, обслуживается dedicated-блоком точного размера через aligned `operator new`; bump-позиция не меняется;
- если для помещающегося запроса `allocateBlock()` вернул `nullptr`, арена один раз выделяет обычный блок `geometry.blockSize` через aligned `operator new` и делает его текущим; при отказе этого выделения возвращается `nullptr` без попытки dedicated-блока;
- heap-блоки освобождаются aligned `operator delete` в `reset()`/финальном deleter, source-блоки по-прежнему возвращаются источнику;
- `reset()` освобождает все блоки, кроме первого, и восстанавливает bump-позицию; старые указатели становятся недействительны.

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
