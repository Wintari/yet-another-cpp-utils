# allocators

Header-only библиотека блочного и bump-аллоцирования. Публичные имена находятся в namespace `yautils::allocators`. Заголовки:

- `blockAllocator.hpp` — `BlockAllocator<blockBytes, alignment, blocksPerChunk>`;
- `blockSource.hpp` — concept `BlockSource`;
- `arena.hpp` — нетемплейная `Arena`, `makeArena(...)`, `makeArena()` и `defaultArenaBlockSize`.

```cpp
#include <yautils/allocators/arena.hpp>
#include <yautils/allocators/blockAllocator.hpp>

int main()
{
    yautils::allocators::BlockAllocator<256, 16, 2> source;
    auto arena = yautils::allocators::makeArena(source);
    if (not arena)
    {
        return 1;
    }

    auto* bytes = arena->allocate(16, 16);
    return bytes != nullptr ? 0 : 1;
}
```

## BlockAllocator

- `blockBytes` — любой размер не меньше `sizeof(void*)`; он не округляется до степени двойки и не обязан быть ей кратен. `blockSize()` возвращает `blockBytes`.
- `alignment` — явная степень двойки не меньше `alignof(void*)`; `blockAlignment()` возвращает её. Недопустимая геометрия и переполнение её вычислений отвергаются `static_assert`.
- `blocksPerChunk` — число блоков в одном `new`-фрагменте, строго больше нуля.
- Шаг слотов `slotStride = alignUp(blockBytes, alignment)`, поэтому каждый следующий блок фрагмента тоже выровнен. Блоки не перекрываются, каждый предоставляет ровно `blockBytes` байт; метаданные и выравнивающий padding находятся после области блоков в том же фрагменте.
- Фрагмент получается одной аллокацией `::operator new(chunkBytes, std::align_val_t{chunkAlignment}, std::nothrow)` и освобождается парным aligned delete. Дополнительных узлов для списков нет: ссылки живут в самих блоках и хвостовом заголовке фрагмента.
- `allocateBlock()` сначала берёт блок из LIFO-стека свободных блоков. Новый фрагмент запрашивается только когда стек пуст. `releaseBlock(block)` кладёт ссылку в первые байты освобождённого блока, поэтому следующий `allocateBlock()` вернёт именно его. `releaseBlock(nullptr)` ничего не делает.
- Разрушение `BlockAllocator` освобождает все фрагменты, даже если блоки не были возвращены. После этого все выданные указатели недействительны. Возвращать чужой или дважды освобождённый блок, а также использовать блок после `releaseBlock`, запрещено. Аллокатор нельзя копировать или перемещать.
- При отказе aligned `new` `allocateBlock()` возвращает `nullptr`; существующие фрагменты и выданные блоки остаются действительными, повтор разрешён.

## Arena

`Arena` — final-класс без шаблонных параметров, публично наследующий `yautils::intrusive::RefCounted<Arena, details::ArenaDeleter>`; копирование и перемещение удалены, создание возможно только через `makeArena`. Собственных `addRef`/`release` и поля счётчика нет: протокол и атомарный счётчик берутся из базы. Кастомный stateless `ArenaDeleter` нужен, потому что объект размещён в блоке и обычный `delete` недопустим. `ArenaDeleter` копирует таблицу источника, переносит список блоков, вызывает деструктор без `delete` и затем возвращает блоки источнику. Владелец — `yautils::intrusive::Ptr<Arena>`: копии разделяют владение, последний владелец уничтожает arena. `Arena::allocate` и операции источника требуют внешней синхронизации.

```cpp
[[nodiscard]] std::byte* allocate(
    std::size_t size, std::size_t alignment = alignof(std::max_align_t)) noexcept;
```

- `alignment` должен быть ненулевой степенью двойки; недопустимое значение завершает программу через `std::terminate`, даже если `size == 0`. Проверка alignment выполняется первой. При допустимом alignment запрос нулевого размера возвращает `nullptr` без изменения состояния.
- Успешный запрос возвращает `size` непрерывных байт с указанным выравниванием. `allocate` не инициализирует память и не вызывает конструкторы или деструкторы; заголовков на объект нет. `Arena` не вызывает деструкторы; завершение жизней размещённых объектов до `reset()` или освобождения последнего `Ptr<Arena>` остаётся ответственностью пользователя.
- Первый блок раскладывается как `BlockHeader | padding | Arena | bump-данные`; последующие — `BlockHeader | padding | bump-данные`. `BlockHeader` и сам объект `Arena` размещаются через placement new; весь объект `Arena`, список блоков и ссылки находятся в полученных блоках без вспомогательной аллокации.
- `create<ValueT>(arguments...)` создаёт один объект через placement new и возвращает `ValueT*`; вызов доступен только для объектного типа, не являющегося массивом, nothrow-конструируемого из аргументов. При отказе аллокации возвращается `nullptr` без вызова конструктора. Деструктор не регистрируется, его вызывает пользователь.
- `createArray<ValueT>(count)` создаёт один объект массива `ValueT[count]` с `count` value-initialized элементами и возвращает указатель на первый. Тип должен быть не-массивным объектным и nothrow-default-constructible. При `count == 0` или переполнении `count * sizeof(ValueT)` возвращается `nullptr` без обращения к источнику; при отказе аллокации ни один элемент не конструируется.
- `reset()` возвращает источнику все блоки, кроме первого (home), восстанавливает bump-позицию сразу после встроенного объекта `Arena` и оставляет arena пригодной для дальнейших выделений. Источник, геометрия и счётчик ссылок не меняются, `allocateBlock` и деструкторы не вызываются. Все ранее выданные raw-указатели после `reset()` недействительны по контракту: arena их не отслеживает и проверить обращение не может, поэтому использовать их нельзя.
- `addRef()` и `release()` наследуются от `RefCounted<Arena, details::ArenaDeleter>` и являются публичной частью протокола `yautils::intrusive::Ptr`, а не пользовательским API освобождения. Последний `release()` вызывает кастомный deleter: тот вызывает деструктор `Arena` и после этого возвращает источнику все оставшиеся блоки. `Ptr::reset()` — обычная операция владения и не переименовывается.

- Пока текущий блок вмещает выровненный запрос, `allocate` только вычисляет padding и сдвигает bump-позицию. Обращений к источнику, обхода списка или чтения атомарного счётчика на этом пути нет.
- При нехватке места запрашивается ровно один свежий блок у того же источника. До следующего `reset()` хвост старого блока после роста больше не используется. Если свежий блок не вмещает выровненный запрос, он сразу возвращается источнику; предыдущая bump-позиция и список блоков не меняются. Неудачный `allocateBlock()` также оставляет arena пригодной для повтора.
- `makeArena(source)` сохраняет адрес lvalue-источника, указатели на две callback-функции и однажды прочитанную геометрию. Источник не копируется и не уничтожается; он обязан пережить все `Ptr<Arena>`. `blockSize()` и `blockAlignment()` должны быть стабильными; код не читает их повторно.
- `makeArena()` использует статический new-фолбэк: каждый блок имеет размер и выравнивание `defaultArenaBlockSize == 4096` и получается через `::operator new(4096, std::align_val_t{4096}, std::nothrow)` с парным aligned delete. Этот путь действует для первого блока и всех расширений; при отказе выделения возвращается пустой `Ptr`.

### Пример: `BlockAllocator` как источник `Arena`

```cpp
#include <yautils/allocators/blockAllocator.hpp>
#include <yautils/allocators/arena.hpp>

#include <new>

struct Point
{
    int x;
    int y;
};

int main()
{
    using namespace yautils::allocators;

    BlockAllocator<4096, 4096, 16> blockSource;
    {
        auto arena = makeArena(blockSource);
        if (not arena)
        {
            return 1;
        }

        auto* point = arena->create<Point>(3, 4);
        if (point == nullptr)
        {
            return 1;
        }
        point->~Point();

        arena->reset();  // all non-home blocks are already back in blockSource

        auto* values = arena->createArray<int>(4);
        if (values == nullptr)
        {
            return 1;
        }
        values[0] = 42;
    }  // final release returns the remaining home block to blockSource

    return blockSource.allocateBlock() != nullptr ? 0 : 1;
}
```

### BlockSource

```cpp
template <typename SourceT>
concept BlockSource = requires(SourceT& source, void* block) {
    { source.blockSize() } noexcept -> std::convertible_to<std::size_t>;
    { source.blockAlignment() } noexcept -> std::convertible_to<std::size_t>;
    { source.allocateBlock() } noexcept -> std::convertible_to<void*>;
    { source.releaseBlock(block) } noexcept;
};
```

`blockSize()` должен возвращать положительный стабильный размер, `blockAlignment()` — стабильную степень двойки не меньше `alignof(void*)`. Каждый `allocateBlock()` возвращает `nullptr` либо блок не меньше `blockSize()` байт, начинающийся на адресе, кратном `blockAlignment()`; `releaseBlock` принимает такие блоки обратно. `BlockAllocator<...>` удовлетворяет `BlockSource`.

## CMake

```cmake
find_package(cpp_utils CONFIG REQUIRED)
target_link_libraries(app PRIVATE cpp_utils::allocators)
```

Цель `cpp_utils::allocators` транзитивно подключает `cpp_utils::intrusiveContainers` и `cpp_utils::intrusivePtr`; библиотека header-only и собирается с `-fno-exceptions -fno-rtti`.

Тесты: `libs/allocators/tests/blockAllocatorTests.cpp`, `libs/allocators/tests/arenaTests.cpp` и двух-TU проверка `arenaSecondTranslationUnit.cpp`; запуск — `ctest --test-dir build --output-on-failure -R cpp_utils_allocators`.
