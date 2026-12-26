# intrusiveContainers

Header-only интрузивные контейнеры в namespace `yautils::intrusive`. Ссылки находятся внутри самих элементов; контейнеры не владеют элементами и ничего не аллоцируют. Каждая сущность имеет собственный заголовок в `yautils/intrusiveContainers/`:

- `link.hpp` — `Link<ValueT>`, встроенная ссылка на следующий элемент;
- `list.hpp` — `List<ValueT>`, односвязный список с O(1) операциями с обоих концов;
- `stack.hpp` — `Stack<ValueT>`, LIFO-адаптер над `List`;
- `queue.hpp` — `Queue<ValueT>`, FIFO-адаптер над `List`.

```cpp
#include <yautils/intrusiveContainers/link.hpp>
#include <yautils/intrusiveContainers/queue.hpp>

struct Entry : yautils::intrusive::Link<Entry>
{
    explicit Entry(int initialValue) noexcept : value(initialValue) {}

    int value;
};

int main()
{
    Entry first(1);
    Entry second(2);

    yautils::intrusive::Queue<Entry> queue;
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

- `Link<ValueT>` — встроенная ссылка. Наследуй её публично: `struct Node : yautils::intrusive::Link<Node>`. Ссылка non-copyable и non-movable, её деструктор protected; наследник должен разрушаться обычным образом.
- `List<ValueT>` хранит голову, хвост и счётчик (O(1) `size()`), поддерживает `empty()`, `front()`, `back()`, `pushFront()`, `pushBack()`, `popFront()`; `popBack` нет. `front()`/`back()`/`nextOf()` имеют const-перегрузки, возвращающие `const ValueT*`.
- `nextOf(node)` возвращает следующий элемент; обход: `for (auto* node = list.front(); node != nullptr; node = list.nextOf(node))`. Вызов `nextOf` для узла не из этого списка нарушает предусловие.
- `pushFront`/`pushBack` принимают непустой узел, не находящийся ни в одном списке. Списки не владеют узлами и не вызывают их деструкторы; узел должен пережить своё пребывание в контейнере.
- `popFront()` отцепляет возвращённый узел и очищает его следующую ссылку, поэтому узел можно снова вставить в любой список того же типа. На пустом списке возвращает `nullptr`.
- `Stack<ValueT>`: `push`, `pop`, `top`, `empty`, `size`; LIFO. `Queue<ValueT>`: `push`, `pop`, `front`, `back`, `empty`, `size`; FIFO, все операции O(1). Оба адаптера non-copyable, поддерживают перемещение и не владеют узлами.
- `pop`/`top`/`front`/`back` на пустом адаптере возвращают `nullptr`. Все операции объявлены `noexcept`; библиотека собирается с `-fno-exceptions -fno-rtti`.

Список можно перемещать и менять местами через `swap`; после перемещения источник пуст. Move assignment заменяет последовательность назначения: её прежние узлы больше не входят в список и не изменяются. Копирование контейнеров запрещено. Один узел одновременно может принадлежать только одному контейнеру. Контейнеры не потокобезопасны: внешнюю синхронизацию выполняет вызывающий код.

## CMake

```cmake
find_package(cpp_utils CONFIG REQUIRED)
target_link_libraries(app PRIVATE cpp_utils::intrusiveContainers)
```

Тесты: `libs/intrusiveContainers/tests/intrusiveContainersTests.cpp`; запуск — `ctest --test-dir build --output-on-failure -R cpp_utils_intrusiveContainers_tests`.
