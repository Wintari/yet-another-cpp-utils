# Proposal

## Why

После разрешения ключа `0` bool в PHF-слоте увеличил слот с 16 до 24 байт и заметно ухудшил lookup; одновременно выяснилось, что `elementAt` helper мешает оптимизации. Нужно перейти на pointer-слоты, которые естественно используют nullptr как признак отсутствия и хранят значения в статическом `Entries`-объекте, а также запретить бессмысленное копирование таблицы.

## What Changes

- PHF-слот: `{KeyT key; const ValueT* value}`; `value = &Entries[i].second` (template-parameter object имеет статическое хранилище), `nullptr` — пустой слот. `find`: при несовпадении ключа вернуть nullptr, иначе вернуть value; отдельный bool/нулевой sentinel не нужен.
- Pointer-Swiss fallback без `control` для случая, когда PHF-бюджет исчерпан при N ≤ 64: тот же pointer-слот, `nullptr` означает пустой слот и останавливает линейное пробирование.
- Для N > 64 оставить прежний SoA Swiss с отдельным `control`: на больших N он быстрее pointer-варианта по замерам.
- Удалить `elementAt` helper; использовать прямой доступ к массивам, чтобы не терять оптимизацию.
- Сделать все типы таблиц non-copyable и non-movable; `makeMap<Entries>()` остаётся consteval и возвращает prvalue через guaranteed copy elision.
- Обновить тесты (noncopyable, pointer fallback), README и OpenSpec-дельту; добавить замеры.

## Capabilities

### New Capabilities


### Modified Capabilities

- `static-hash`: `Compile-time map construction` дополняется запретом копирования/перемещения таблиц; остальные требования не меняются.

## Impact

Затрагиваются `libs/staticHash/include/yautils/staticHash.hpp`, тесты, README и новая OpenSpec-дельта. Публичные `makeMap<Entries>()` и `find` сохраняют сигнатуру; тип таблицы по-прежнему зависит от плана и используется через `auto`. Таблицы становятся non-copyable/non-movable.
