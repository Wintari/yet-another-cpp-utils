# intrusiveContainers

Header-only интрузивные контейнеры: односвязный список `IntrusiveSinglyList`, а поверх него LIFO-стек `IntrusiveStack` и FIFO-очередь `IntrusiveQueue`. Ссылки находятся внутри самих элементов; контейнеры не владеют элементами и ничего не аллоцируют.

```cpp
#include "yautils/intrusiveContainers.hpp"

struct Entry : yautils::IntrusiveSinglyListLink<Entry>
{
    explicit Entry(int initialValue) noexcept : value(initialValue) {}

    int value;
};

int main()
{
    Entry first(1);
    Entry second(2);

    yautils::IntrusiveQueue<Entry> queue;
    queue.push(&first);
    queue.push(&second);
    if (queue.front() != &first or queue.pop() != &first)
    {
        return 1;
    }
    return queue.back() == &second ? 0 : 1;
}
```

## API

- `IntrusiveSinglyListLink<ValueT>` — встроенная ссылка на следующий элемент. Наследуй её публично: `struct Node : yautils::IntrusiveSinglyListLink<Node>`. Ссылка non-copyable и non-movable, её деструктор protected; наследник должен быть destructible обычным образом.
- `IntrusiveSinglyList<ValueT>` хранит голову, хвост и счётчик (O(1) `size()`), поддерживает `empty()`, `front()`, `back()`, `pushFront()`, `pushBack()`, `popFront()`, `popBack` нет. `front()`/`back()`/`nextOf()` имеют const-перегрузки, возвращающие `const ValueT*`.
- `nextOf(node)` возвращает следующий элемент; обход: `for (auto* node = list.front(); node != nullptr; node = list.nextOf(node))`. Вызов `nextOf` для узла не из этого списка нарушает предусловие.
- `pushFront`/`pushBack` принимают непустой узел, не находящийся ни в одном списке. Списки не владеют узлами и не вызывают их деструкторы; узел должен пережить своё пребывание в контейнере.
- `popFront()` отцепляет возвращённый узел и очищает его следующую ссылку, поэтому узел можно снова вставить в любой список того же типа. На пустом списке возвращает `nullptr`.
- `IntrusiveStack<ValueT>`: `push`, `pop`, `top`, `empty`, `size`; LIFO. `IntrusiveQueue<ValueT>`: `push`, `pop`, `front`, `back`, `empty`, `size`; FIFO, все операции O(1). Оба адаптера non-copyable, поддерживают перемещение и не владеют узлами.
- `pop`/`top`/`front`/`back` на пустом адаптере возвращают `nullptr`. Все операции объявлены `noexcept`; библиотека собирается с `-fno-exceptions -fno-rtti`.

Список можно перемещать и менять местами через `swap`; после перемещения источник пуст. Копирование контейнеров запрещено. Один узел одновременно может принадлежать только одному контейнеру. Контейнеры не потокобезопасны: внешнюю синхронизацию выполняет вызывающий код.

## CMake

```cmake
find_package(cpp_utils CONFIG REQUIRED)
target_link_libraries(app PRIVATE cpp_utils::intrusiveContainers)
```

Тесты: `libs/intrusiveContainers/tests/intrusiveContainersTests.cpp`; запуск — `ctest --test-dir build --output-on-failure -R cpp_utils_intrusiveContainers_tests`.
