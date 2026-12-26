# intrusiveContainers

Интрузивные контейнеры: ссылки находятся внутри элементов, контейнер не владеет узлами и не выделяет память. Публичные имена — `yautils::intrusive::*`.

```cpp
#include <yautils/intrusiveContainers/queue.hpp>

struct Entry : yautils::intrusive::Link<Entry> { int value; };

Entry first {1}, second {2};
yautils::intrusive::Queue<Entry> queue;
queue.push(&first);
queue.push(&second);
auto* value = queue.pop();
```

## API

- `Link<ValueT>` — встроенная ссылка; наследуй публично: `struct Node : yautils::intrusive::Link<Node>`;
- `List<ValueT>` — односвязный список: `pushFront`, `pushBack`, `popFront`, `front`, `back`, `nextOf`, `swap`, `empty`, `size`;
- `Stack<ValueT>` — LIFO-адаптер: `push`, `pop`, `top`, `empty`, `size`;
- `Queue<ValueT>` — FIFO-адаптер: `push`, `pop`, `front`, `back`, `empty`, `size`;
- все операции — O(1), `noexcept`, без аллокаций.

## Ограничения

- контейнер не владеет элементами и не вызывает их деструкторы; узел должен пережить своё пребывание в списке;
- копирование запрещено; поддерживаются перемещение и `swap`;
- один узел одновременно может принадлежать только одному контейнеру;
- нет `popBack`, итераторов и потокобезопасности (синхронизация — на вызывающем);
- `nextOf(node)` возвращает следующий узел; обход начинается с `front()` и заканчивается `nullptr`.

## CMake

```cmake
target_link_libraries(app PRIVATE yautils::intrusiveContainers)
```
