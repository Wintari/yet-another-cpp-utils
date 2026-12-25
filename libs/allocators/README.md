# allocators

Header-only библиотека блочного и bump-аллоцирования. Публичные имена находятся в namespace `yautils::allocators`. Заголовки:

- `blockAllocator.hpp` — `BlockAllocator<blockBytes, alignment, blocksPerChunk>`;
- `blockSource.hpp` — concept `BlockSource`;
- `arena.hpp` — нетемплейная `Arena`, `makeArena(...)`, `makeArena()` и `defaultArenaBlockSize`.

```cpp
#include "yautils/allocators/arena.hpp"
#include "yautils/allocators/blockAllocator.hpp"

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

`Arena` — final-класс без шаблонных параметров; копирование и перемещение удалены, создание возможно только через `makeArena`. Владелец — `yautils::intrusive::Ptr<Arena>`: копии разделяют владение, последний владелец уничтожает arena и возвращает источнику все блоки, кроме первого (home), содержащего объект `Arena`. Счётчик ссылок атомарен, но `Arena::allocate` и операции источника требуют внешней синхронизации.

```cpp
[[nodiscard]] std::byte* allocate(
    std::size_t size, std::size_t alignment = alignof(std::max_align_t)) noexcept;
```

- `alignment` должен быть ненулевой степенью двойки; недопустимое значение завершает программу через `std::terminate`, даже если `size == 0`. Проверка alignment выполняется первой. При допустимом alignment запрос нулевого размера возвращает `nullptr` без изменения состояния.
- Успешный запрос возвращает `size` непрерывных байт с указанным выравниванием. Память не инициализируется, конструкторы и деструкторы объектов не вызываются, заголовков на объект нет. Пользователь сам завершает жизни размещённых объектов до освобождения последнего `Ptr<Arena>`.
- Первый блок раскладывается как `BlockHeader | padding | Arena | bump-данные`; последующие — `BlockHeader | padding | bump-данные`. `BlockHeader` и сам объект `Arena` размещаются через placement new; весь объект `Arena`, список блоков и ссылки находятся в полученных блоках без вспомогательной аллокации.
- Первый (home) блок при финальном `release` не передаётся в `releaseBlock` и остаётся выделенным; возвращаются все остальные блоки. Для `makeArena()` это значит, что первое 4096-байтное new-выделение не освобождается; для `BlockAllocator` home-блок остаётся занятым до разрушения аллокатора, а пользовательский источник и его владелец отвечают за его дальнейшую судьбу.
- Пока текущий блок вмещает выровненный запрос, `allocate` только вычисляет padding и сдвигает bump-позицию. Обращений к источнику, обхода списка или чтения атомарного счётчика на этом пути нет.
- При нехватке места запрашивается ровно один свежий блок у того же источника. Хвост старого блока после роста больше не используется. Если свежий блок не вмещает выровненный запрос, он сразу возвращается источнику; предыдущая bump-позиция и список блоков не меняются. Неудачный `allocateBlock()` также оставляет arena пригодной для повтора.
- `makeArena(source)` сохраняет адрес lvalue-источника, указатели на две callback-функции и однажды прочитанную геометрию. Источник не копируется и не уничтожается; он обязан пережить все `Ptr<Arena>`. `blockSize()` и `blockAlignment()` должны быть стабильными; код не читает их повторно.
- `makeArena()` использует статический new-фолбэк: каждый блок имеет размер и выравнивание `defaultArenaBlockSize == 4096` и получается через `::operator new(4096, std::align_val_t{4096}, std::nothrow)`. Возвращаемые не-home блоки освобождаются парным aligned delete. Этот путь действует для первого блока и всех расширений; при отказе выделения возвращается пустой `Ptr`.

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
