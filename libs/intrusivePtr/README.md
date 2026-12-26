# intrusivePtr

Header-only интрузивный умный указатель с атомарным счётчиком внутри объекта. Публичные имена находятся в namespace `yautils::intrusive`. Заголовки:

- `ptr.hpp` — `Ptr<ValueT>` и фабрика `make<ValueT>(arguments...)`;
- `refCounted.hpp` — `RefCounted<DerivedT>`.

```cpp
#include <yautils/intrusivePtr/ptr.hpp>
#include <yautils/intrusivePtr/refCounted.hpp>

struct Node final : yautils::intrusive::RefCounted<Node>
{
    explicit Node(int initialValue) noexcept : value(initialValue) {}

    int value;
};

int main()
{
    auto node = yautils::intrusive::make<Node>(42);
    auto copy = node;
    node.reset();
    return copy->value == 42 ? 0 : 1;
}
```

## API

- `Ptr<ValueT>` хранит один владеющий `ValueT*`, без отдельного control block и без виртуальной таблицы. Сырой указатель становится владением с вызовом `addRef()`; пустой `Ptr` не вызывает ничего. Тип должен иметь публичные `noexcept` `addRef()` и `release()`, а также доступный `noexcept` деструктор.
- Копирование вызывает `addRef()`. Перемещение забирает указатель и оставляет источник пустым, не меняя счётчик. Присваивание использует copy-and-swap, self-copy безопасен, `reset()` и деструктор освобождают ровно одну ссылку. После последнего `release()` объект удаляется через `delete`.
- Наблюдение: `get()`, `operator*`, `operator->`, явный `operator bool`, `swap(Ptr&)`. Разыменование пустого указателя завершает программу через `std::terminate()`. `get()` и `operator bool` безопасны для пустого состояния.
- `Ptr<DerivedT>` неявно конвертируется в `Ptr<BaseT>`, если `DerivedT*` приводится к `BaseT*`: копирующая конвертация делает `addRef()`, перемещающая забирает владение и оставляет источник пустым, конвертирующее присваивание освобождает прежнюю цель. Обратное сужение не разрешено.
- `RefCounted<DerivedT>` — CRTP-база с `std::atomic<std::size_t>`, стартующим с нуля. `addRef()` использует relaxed-инкремент, `release()` — `fetch_sub` с `acq_rel` и удаляет объект при переходе 1→0. Копирование и перемещение счётчика удалены. `DerivedT` должен быть `final` либо иметь виртуальный деструктор: иначе `release()` отвергается `static_assert`. Для полиморфной иерархии наследуй `RefCounted<Base>` от `Base` с виртуальным деструктором и конвертируй `Ptr<Derived>` в `Ptr<Base>`. Необязательный второй параметр `DeleterT` (по умолчанию `std::default_delete<DerivedT>`) задаёт deleter как у `std::unique_ptr`: он должен быть `noexcept`-вызываемым с `DerivedT*`, вызывается один раз на последнем release. Stateful deleter передаётся в конструктор `RefCounted<DerivedT, DeleterT>`; deleter должен быть `noexcept`-move-constructible и вызывается после переноса в локальный объект, поэтому переживает удаление объекта.
- `make<ValueT>(arguments...)` из `ptr.hpp` размещает объект через `new (std::nothrow)`, возвращает пустой `Ptr` при отказе выделения и требует, чтобы `ValueT` был nothrow-конструируем из переданных аргументов и удовлетворял протоколу `Ptr`. Для `RefCounted`-типа новый объект стартует с нуля, а возвращённый `Ptr` переводит его в единицу.
- Собственный тип может использовать `Ptr` без `RefCounted`: достаточно публичных `noexcept` `addRef()`, `release()` и доступного `noexcept` деструктора. Начальный счётчик до первой владеющей ссылки должен быть нулём — это контракт типа.
- Счётчик атомарен для копирования и освобождения разными владельцами в разных потоках. Сам объект и операции с ним требуют внешней синхронизации. Циклы и `weak_ptr` не поддерживаются. Все операции объявлены `noexcept`; библиотека собирается с `-fno-exceptions -fno-rtti`.

## CMake

```cmake
find_package(cpp_utils CONFIG REQUIRED)
target_link_libraries(app PRIVATE cpp_utils::intrusivePtr)
```

Тесты: `libs/intrusivePtr/tests/intrusivePtrTests.cpp`; запуск — `ctest --test-dir build --output-on-failure -R cpp_utils_intrusivePtr`.
