# Design

## Context

См. `proposal.md`. После разрешения ключа `0` PHF-слот `{key, value, bool}` стал 24 байта (8+8+1+padding) при 16 байтах старого sentinel-слота; замер показал рост latency. Кроме того, `elementAt` helper, добавленный ради lint, вызвал большую регрессию miss-latency в реальном `makeMap` (см. ниже). Нужно выбрать pointer-раскладку и проверить, где реально проходит граница latency.

## Goals / Non-Goals

**Goals:**

- Убрать bool из PHF-слота и сделать nullptr признаком отсутствия значения, сохранив поддержку ключа `0`.
- Использовать для fallback после исчерпания PHF-бюджета pointer-Swiss без массива `control`.
- Сделать все типы таблиц non-copyable/non-movable.
- Устранить `elementAt`-регрессию и не тащить копии значений в таблицу без нужды.

**Non-Goals:**

- Не менять публичные `makeMap<Entries>()`, `find`, `maxKeys` и пороги seed-поиска.
- Не переводить N > 64 на pointer-Swiss: там `control` быстрее.
- Не менять тип `Entries` на pair-of-arrays.

## Decisions

### Значения остаются в template-parameter object `Entries`

`Entries` — non-type template parameter, его объект имеет статическое хранилище. Слот хранит `ValueT const*`, полученный как `&Entries[i].second`, поэтому копия значений в таблицу не нужна и указатель валиден в constant expression. Это принципиально: указатель на собственный dense-массив внутри возвращаемого `consteval`-объекта Clang отвергает («pointer to subobject of temporary is not a constant expression»), даже если сделать таблицу noncopyable. Указатель на шаблонный объект `Entries` принимается.

`PerfectMap::Slot` = `{KeyT key; const ValueT* value;}`. Пустой слот имеет `value == nullptr`; отдельный bool или sentinel по ключу не нужен. `find` для PHF:

```cpp
const auto& slot = slots[index];
if (slot.key != key) return nullptr;
return slot.value;
```

Отдельная проверка `value == nullptr` не нужна: пустой слот имеет default-ключ `0` и `value == nullptr`, поэтому запрос ключа `0` вернёт nullptr (или валидный указатель, если `0` действительно присутствует).

### Swiss fallback — pointer-слоты без control

`PointerSwissMap` (N ≤ 64, PHF-бюджет исчерпан) использует тот же слот `{KeyT key; const ValueT* value;}` и `nullptr` как признак пустого слота. Это даёт 16-байтовый слот и не требует `control`. Линейное пробирование: `value == nullptr` — конец пробирования; `key == query` — попадание.

Для N > 64 остаётся прежний `SwissMap` c SoA `control`/`keys`/`values`: замеры на N=1024 показали, что pointer-вариант проигрывает по miss (при размере 65 536 против 69 632 Б). То есть термин «fallback» — это ветка после неудачного PHF-поиска; большие N идут напрямую в control-Swiss.

### Non-copyable/non-movable таблицы

Общий `detail::NonCopyableTable` удаляет copy/move-конструкторы и присваивания; все карты наследуют его. `makeMap<Entries>()` возвращает prvalue, поэтому `inline constexpr auto table = makeMap<entries>()` работает за счёт guaranteed copy elision. Копировать таблицу бессмысленно: указатели ведут в тот же статический Entries, а владельцем таблицы является конкретный constexpr-объект.

### Убрать elementAt

В замере на N=64 PHF bool-слот с `elementAt` давал ~2.25 hit / 3.33 miss, а тот же layout с прямым доступом к массиву — ~2.0 / 1.74. После перехода на pointer-слоты helper удалён полностью; вместо него прямой доступ через локальные `data()`-указатели. Это же вернуло ожидаемую скорость pointer-раскладке.

### Почему не dense-массив и не pair of arrays

- Pair-of-arrays (`std::pair<std::array<KeyT,N>, std::array<ValueT,N>>`) не дал ускорения PHF: hit 1.83–1.92 против 1.81–1.89, miss одинаковый; менять публичный тип `Entries` не стоит.
- Собственный dense-массив указателей требует либо индексов (лишняя зависимая загрузка), либо указателей на subobject временного объекта (запрещено в consteval). Указатель на `Entries` решает это без изменений API.
- Индексный dense-layout уменьшает память, но прототип не показал стабильного выигрыша по latency; отложено.

## Замеры

Clang 23.1.8, `-O3`, 1 lane, `rdtsc`, 8-байтовые ключи/значения; минимум из 25 блоков (median сильно шумел).

| вариант | sizeof | hit | miss |
|---|---:|---:|---:|
| PHF, старый sentinel 16B (0 невалиден) | 4160 | 1.47–1.55 | 1.32–1.37 |
| PHF, bool-слот 24B | 6208 | 2.04–2.12 | 1.74–1.81 |
| PHF, `key + pointer → Entries` | **4160** | **1.83–1.92** | **1.28–1.29** |
| N=64 fallback keyset: control-Swiss | 4352 | 2.04–2.06 | 1.85–1.87 |
| N=64 fallback keyset: pointer-Swiss | 4096 | 2.08–2.11 | 1.91–1.95 |
| N=1024: control-Swiss | 69632 | 2.24–2.40 | 2.00–2.02 |
| N=1024: pointer-Swiss | 65536 | 2.42–2.47 | 2.56–2.67 |

Pointer-Swiss на N=64 fallback чуть медленнее control (~2–5%), но выбран пользователем как более простой fallback без control; для N > 64 control остаётся быстрее. PHF с указателем на Entries — лучший вариант по скорости и памяти; отправная точка — старый sentinel, запрещённый из-за ключа 0.

## Risks / Trade-offs

- [Pointer-Swiss fallback немного медленнее control на N≤64] → принято ради единого pointer-слота без control; N>64 использует более быстрый control-Swiss.
- [Указатель на `Entries` зависит от времени жизни template-parameter object] → он статический; проверено constexpr-компиляцией и тестами. Указатели на собственные массивы таблицы не используются.
- [Non-copyable ломает код, который копировал таблицу] → копирование бессмысленно и теперь явно запрещено; возврат из makeMap остаётся корректным через copy elision.
- [Абсолютные циклы зависят от машины и шума] → выводы основаны на относительных сравнениях в одном процессе; числа в design — ориентир, не контракт.

## Профилирование VTune

- `vtune.exe` 2026.8.1 найден в `D:\Program Files (x86)\Intel\oneAPI\vtune\2026.8\bin64`; CLI работает. `uarch-exploration` падает с «Cannot enable Hardware Event-Based Sampling or Hardware Tracing»: нужен загруженный sampling driver или запуск от администратора. Текущая оболочка имеет medium integrity, а политика запрещает повышение прав. `amplxe-sepreg.exe` тоже требует elevation.
- `hotspots -knob sampling-mode=sw` работает (10 мс интервал, поэтому числа — ориентир). Для `vtuneTarget.exe` (1 млрд lookup): PHF64 — 0.682 с CPU, `run` 0.396 с и `PerfectMap::find` 0.286 с; pointer-Swiss64 — 1.009 с, `run` 0.507 с и `PointerSwissMap::find` 0.502 с; Swiss256 — 0.950 с, `find` 0.682 с; Swiss1024 — 1.218 с, `find` 0.605 с. Внутри PHF-`find` больше всего сэмплов на строке загрузки слота (263) — ~36%, на вычислении индекса/хэша (262) — ~29%, на проверке ключа/возврате (264) — ~13%.
- Orbit Profiler 1.0.2 из `D:\Desktop\ORBIT_PROFILER_1.0.2` — GUI с manifest, требующим elevation: прямой запуск возвращает «The requested operation requires elevation». Попытка CUA получила таймаут согласия; не повторялась.
- Вывод: программные hotspots локализуют время в `find` (загрузка слота + хэш), но отличить memory bound от latency/branch bound без hardware counters нельзя. Для этого нужен запуск VTune от администратора (или зарегистрированный sampling driver).
