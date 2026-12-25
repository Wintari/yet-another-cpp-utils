#include "yautils/intrusiveContainers/link.hpp"
#include "yautils/intrusiveContainers/list.hpp"
#include "yautils/intrusiveContainers/queue.hpp"
#include "yautils/intrusiveContainers/stack.hpp"

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <type_traits>
#include <utility>

namespace
{
std::size_t& allocationCount()
{
    static std::size_t count = 0;
    return count;
}
}  // namespace

void* operator new(std::size_t size)
{
    ++allocationCount();
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory, cppcoreguidelines-no-malloc): replacement global allocator
    if (void* memory = std::malloc(size == 0 ? 1 : size))
    {
        return memory;
    }
    std::terminate();
}

void* operator new[](std::size_t size)
{
    return ::operator new(size);
}

void operator delete(void* memory) noexcept
{
    // NOLINTNEXTLINE(cppcoreguidelines-owning-memory, cppcoreguidelines-no-malloc): replacement global deallocator
    std::free(memory);
}

void operator delete[](void* memory) noexcept
{
    ::operator delete(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    ::operator delete(memory);
}

void operator delete[](void* memory, std::size_t) noexcept
{
    ::operator delete(memory);
}

namespace
{
int& failures()
{
    static int count = 0;
    return count;
}

void check(bool condition, const char* what)
{
    if (not condition)
    {
        std::cerr << "FAIL: " << what << "\n";
        ++failures();
    }
}

struct Item : yautils::intrusive::Link<Item>
{
    int value;

    explicit Item(int initialValue) noexcept : value(initialValue) {}
};

struct Tracked : yautils::intrusive::Link<Tracked>
{
    static inline int destroyedCount = 0;

    int value;

    explicit Tracked(int initialValue) noexcept : value(initialValue) {}
    Tracked(const Tracked&)            = delete;
    Tracked& operator=(const Tracked&) = delete;
    Tracked(Tracked&&)                 = delete;
    Tracked& operator=(Tracked&&)      = delete;
    ~Tracked() noexcept { ++destroyedCount; }
};

using List  = yautils::intrusive::List<Item>;
using Stack = yautils::intrusive::Stack<Item>;
using Queue = yautils::intrusive::Queue<Item>;

static_assert(not std::is_copy_constructible_v<List>);
static_assert(not std::is_copy_assignable_v<List>);
static_assert(std::is_move_constructible_v<List>);
static_assert(std::is_move_assignable_v<List>);
static_assert(not std::is_copy_constructible_v<Stack>);
static_assert(not std::is_copy_assignable_v<Stack>);
static_assert(std::is_move_constructible_v<Stack>);
static_assert(std::is_move_assignable_v<Stack>);
static_assert(not std::is_copy_constructible_v<Queue>);
static_assert(not std::is_copy_assignable_v<Queue>);
static_assert(std::is_move_constructible_v<Queue>);
static_assert(std::is_move_assignable_v<Queue>);
static_assert(not std::is_copy_constructible_v<yautils::intrusive::Link<Item>>);
static_assert(not std::is_move_constructible_v<yautils::intrusive::Link<Item>>);

static_assert(noexcept(std::declval<List&>().pushFront(std::declval<Item*>())));
static_assert(noexcept(std::declval<List&>().pushBack(std::declval<Item*>())));
static_assert(noexcept(std::declval<List&>().popFront()));
static_assert(noexcept(std::declval<List&>().front()));
static_assert(noexcept(std::declval<List&>().back()));
static_assert(noexcept(std::declval<List&>().empty()));
static_assert(noexcept(std::declval<List&>().size()));
static_assert(noexcept(std::declval<List&>().nextOf(std::declval<Item*>())));
static_assert(noexcept(std::declval<List&>().swap(std::declval<List&>())));
static_assert(noexcept(std::declval<Stack&>().push(std::declval<Item*>())));
static_assert(noexcept(std::declval<Stack&>().pop()));
static_assert(noexcept(std::declval<Stack&>().top()));
static_assert(noexcept(std::declval<Queue&>().push(std::declval<Item*>())));
static_assert(noexcept(std::declval<Queue&>().pop()));
static_assert(noexcept(std::declval<Queue&>().front()));
static_assert(noexcept(std::declval<Queue&>().back()));

static_assert(std::is_same_v<decltype(std::declval<const List&>().front()), const Item*>);
static_assert(std::is_same_v<decltype(std::declval<const List&>().back()), const Item*>);
static_assert(std::is_same_v<decltype(std::declval<const List&>().nextOf(std::declval<const Item*>())), const Item*>);

void testEmptyList()
{
    List list;
    check(list.empty(), "new list is empty");
    const std::size_t initialSize = list.size();
    check(initialSize == 0, "new list has size zero");
    check(list.front() == nullptr, "empty list has no front");
    check(list.back() == nullptr, "empty list has no back");
    check(list.popFront() == nullptr, "popFront on empty list returns nullptr");
    const std::size_t afterEmptyPop = list.size();
    check(list.empty() and afterEmptyPop == 0, "empty popFront does not change list");
}

void testListOrderAndTraversal()
{
    Item first(1);
    Item second(2);
    Item third(3);
    List list;

    list.pushFront(&first);
    check(list.size() == 1, "pushFront increments size");
    check(list.front() == &first and list.back() == &first, "singleton pushFront sets both ends");
    list.pushFront(&second);
    list.pushBack(&third);
    check(list.size() == 3, "pushFront and pushBack increment size");
    check(list.front() == &second and list.back() == &third, "both ends reflect inserted nodes");
    check(list.nextOf(&second) == &first, "list links follow front-to-back order");
    check(list.nextOf(&first) == &third, "pushBack links after the old tail");
    check(list.nextOf(&third) == nullptr, "tail has no successor");

    const List& constList = list;
    check(constList.front() == &second and constList.back() == &third, "const ends match the list");
    check(constList.nextOf(&second) == &first, "const traversal follows links");

    check(list.popFront() == &second, "popFront returns the front node");
    check(list.size() == 2 and list.front() == &first, "popFront advances the front");
    check(list.popFront() == &first, "popFront returns the next node");
    check(list.front() == &third and list.back() == &third, "remaining singleton has both ends");
    check(list.popFront() == &third, "popFront returns the last node");
    const std::size_t finalSize = list.size();
    check(list.empty() and finalSize == 0, "list is empty after all pops");
    check(list.front() == nullptr and list.back() == nullptr, "empty list clears both ends");
}

void testReinsertAndSwap()
{
    Item first(1);
    Item second(2);
    Item third(3);
    List source;
    List other;

    source.pushBack(&first);
    source.pushBack(&second);
    other.pushFront(&third);
    check(source.popFront() == &first, "first node can be popped for reuse");
    other.pushBack(&first);
    check(other.front() == &third and other.back() == &first, "popped node can be appended elsewhere");
    check(other.size() == 2 and source.size() == 1, "reinsert keeps list sizes consistent");

    source.swap(other);
    check(source.front() == &third and source.back() == &first, "swap transfers the other sequence");
    check(other.front() == &second and other.back() == &second, "swap transfers the old sequence");
    check(source.size() == 2 and other.size() == 1, "swap exchanges element counts");
}

void testMoveSemantics()
{
    Item first(1);
    Item second(2);
    Item third(3);
    List source;
    source.pushBack(&first);
    source.pushBack(&second);
    List              moved(std::move(source));
    const std::size_t movedFromSize =
        source.size();  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move): moved-from state is specified
    check(source.empty() and movedFromSize == 0,
          "moved-from list is empty");  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move)
    check(moved.front() == &first and moved.back() == &second and moved.size() == 2, "move keeps the sequence");

    List destination;
    destination.pushBack(&third);
    destination = std::move(moved);
    const std::size_t assignedFromSize =
        moved.size();  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move): moved-from state is specified
    check(moved.empty() and assignedFromSize == 0,
          "move assignment empties its source");  // NOLINT(bugprone-use-after-move, clang-analyzer-cplusplus.Move)
    check(destination.front() == &first and destination.back() == &second and destination.size() == 2,
          "move assignment replaces the destination sequence");
}

void testStackAdapter()
{
    Item              first(1);
    Item              second(2);
    Item              third(3);
    Stack             stack;
    const std::size_t stackSize = stack.size();
    check(stack.empty() and stackSize == 0, "new stack is empty");
    check(stack.top() == nullptr and stack.pop() == nullptr, "empty stack operations return nullptr");
    stack.push(&first);
    stack.push(&second);
    stack.push(&third);
    check(stack.size() == 3 and stack.top() == &third, "stack top is the newest node");
    check(stack.pop() == &third and stack.pop() == &second and stack.pop() == &first, "stack pops LIFO");
    check(stack.empty(), "stack is empty after popping all nodes");
    stack.push(&first);
    check(stack.top() == &first and stack.size() == 1, "stack can be reused after emptying");

    Stack source;
    source.push(&first);
    source.push(&second);
    Stack moved(std::move(source));
    // NOLINTNEXTLINE(bugprone-use-after-move, clang-analyzer-cplusplus.Move): moved-from state is specified
    check(source.empty() and moved.top() == &second and moved.size() == 2, "moving a stack keeps LIFO order");
}

void testQueueAdapter()
{
    Item              first(1);
    Item              second(2);
    Item              third(3);
    Queue             queue;
    const std::size_t queueSize = queue.size();
    check(queue.empty() and queueSize == 0, "new queue is empty");
    check(queue.front() == nullptr and queue.back() == nullptr, "empty queue observers return nullptr");
    check(queue.pop() == nullptr, "pop from empty queue returns nullptr");
    queue.push(&first);
    queue.push(&second);
    queue.push(&third);
    check(queue.size() == 3 and queue.front() == &first and queue.back() == &third, "queue ends match insertion order");
    check(queue.pop() == &first and queue.pop() == &second and queue.pop() == &third, "queue pops FIFO");
    check(queue.empty(), "queue is empty after popping all nodes");
    queue.push(&second);
    check(queue.front() == &second and queue.back() == &second and queue.size() == 1,
          "queue can be reused after emptying");

    Queue source;
    source.push(&first);
    source.push(&second);
    Queue moved(std::move(source));
    // NOLINTNEXTLINE(bugprone-use-after-move, clang-analyzer-cplusplus.Move): moved-from state is specified
    check(source.empty() and moved.front() == &first and moved.back() == &second and moved.size() == 2,
          "moving a queue keeps FIFO order");
}

void testOwnership()
{
    const int before = Tracked::destroyedCount;
    {
        Tracked first(1);
        Tracked second(2);
        {
            yautils::intrusive::List<Tracked> list;
            list.pushFront(&first);
            list.pushBack(&second);
        }
        check(Tracked::destroyedCount == before, "destroying a list does not destroy its nodes");
        Tracked third(3);
        {
            yautils::intrusive::Stack<Tracked> stack;
            stack.push(&first);
            stack.push(&third);
        }
        check(Tracked::destroyedCount == before, "destroying a stack does not destroy its nodes");
        {
            yautils::intrusive::Queue<Tracked> queue;
            queue.push(&first);
            queue.push(&second);
        }
        check(Tracked::destroyedCount == before, "destroying a queue does not destroy its nodes");
    }
    check(Tracked::destroyedCount == before + 3, "local nodes are destroyed only by their owner");
}

void testOperationsDoNotAllocate()
{
    Item              first(1);
    Item              second(2);
    const std::size_t before = allocationCount();
    {
        List list;
        list.pushFront(&first);
        list.pushBack(&second);
        (void)list.front();
        (void)list.back();
        (void)list.nextOf(&first);
        (void)list.empty();
        (void)list.size();
        (void)list.popFront();
        list.swap(list);
        Stack stack;
        stack.push(&first);
        (void)stack.top();
        (void)stack.pop();
        (void)stack.empty();
        Queue queue;
        queue.push(&first);
        queue.push(&second);
        (void)queue.front();
        (void)queue.back();
        (void)queue.pop();
        (void)queue.size();
    }
    const bool unchanged = allocationCount() == before;
    check(unchanged, "list, stack and queue operations do not allocate");
}
}  // namespace

int main()
{
    testEmptyList();
    testListOrderAndTraversal();
    testReinsertAndSwap();
    testMoveSemantics();
    testStackAdapter();
    testQueueAdapter();
    testOwnership();
    testOperationsDoNotAllocate();
    if (failures() != 0)
    {
        return 1;
    }
    std::cout << "intrusiveContainers tests passed\n";
}
