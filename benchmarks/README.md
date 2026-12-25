# Бенчмарк: BlockAllocator + Arena vs new/delete

Замер сравнивает один и тот же цикл обработки сообщения: создать, записать и проверить поля, уничтожить. Один поток, Release.

## Сценарий

- сообщение — 256 байт (`sizeof(Message) == 256`), alignof 8;
- arena-вариант: один `BlockAllocator<4096, 64, 64>` на прогон, поверх него `makeArena`, затем на каждое сообщение `create<Message>`, обработка, явный вызов деструктора и `arena->reset()`;
- базовый вариант: `new Message(...)`, та же обработка, `delete`;
- один поток, закреплённый за одним логическим CPU в пределах запуска (Windows `SetThreadAffinityMask`);
- Clang 23.1.8, `-std=c++20 -O3 -DNDEBUG -fno-exceptions -fno-rtti`;
- 3 независимых прогона, по 8 раундов, по 131 072 сообщения на стратегию в раунде; порядок стратегий чередуется;
- 24 раунда суммарно, 3 145 728 сообщений на стратегию; 49 152 точки на стратегию;
- 32 768 прогревочных сообщений на стратегию перед замером;
- все сообщения остаются в одном блоке: за замер счётчики `BlockSource` не дали ни одного `allocateBlock`/`releaseBlock` (был только один стартовый `allocateBlock`).

## Как убран оверхед таймера

Одна точка — это **суммарное время 64 последовательных циклов под одной парой `rdtscp`**, делённое на 64.
Так фиксированная стоимость пары меток размазывается на 64 сообщения. Дополнительно измерен средний оверхед пустого такого же 64-циклового пакета: **12.037 нс на пакет**, или **0.188 нс на цикл**; он вычитается из всех значений. Доверительный интервал и хвосты остаются в единицах времени на сообщение.

Важно: `p99` и `p99.9` — квантили **среднего времени на сообщение в 64-цикловом пакете**, а не распределение отдельных сообщений. Без per-operation таймстампа восстановить независимые per-message хвосты нельзя.

## Результат

`mean до` — сырое среднее после деления батча на 64, но до вычитания 0.188 нс/цикл; `mean после` — итоговое значение. Все значения в наносекундах на сообщение.

| Стратегия | mean до | mean после ±95% ДИ | p50 | p90 | p99 | p99.9 | max |
|---|---:|---:|---:|---:|---:|---:|---:|
| BlockAllocator → Arena + reset() | 2.511 | 2.323 ± 0.259 | 2.103 | 2.673 | 4.735 | 7.035 | 145.65 |
| new / delete | 35.668 | 35.480 ± 2.351 | 31.294 | 49.492 | 62.594 | 87.116 | 1309.56 |

Средний цикл new/delete в **15.27×** дольше, чем через BlockAllocator + Arena. По графику: слева средний цикл с 95% ДИ по 24 средним раундов, справа хвосты. `max` чувствителен к отдельным паузам ОС; основной вывод опирается на среднее и p99/p99.9.

![Два графика на одном полотне](results/messageAllocationBenchmark.png)

Машина: Intel Core i5-12400, Windows, TSC ≈ 2.496 ГГц; запуски закреплялись за CPU 8, 4 и 7. Значения относятся к этой машине, а не являются аппаратным порогом.

## Воспроизведение

Из корня code-репозитория (в MSYS2 clang64, чтобы были clang++ и его runtime в PATH):

```powershell
clang++ -std=c++20 -O3 -DNDEBUG -fno-exceptions -fno-rtti -Wall -Wextra -pedantic -Werror `
  -Ilibs/allocators/include -Ilibs/intrusiveContainers/include -Ilibs/intrusivePtr/include `
  benchmarks/messageAllocationBenchmark.cpp -o build/messageAllocationBenchmark.exe
.\build\messageAllocationBenchmark.exe build\messageAllocationBenchmarkSamples.csv
.\build\messageAllocationBenchmark.exe build\messageAllocationBenchmarkSamplesRun2.csv
.\build\messageAllocationBenchmark.exe build\messageAllocationBenchmarkSamplesRun3.csv
python benchmarks/plotMessageAllocationBenchmark.py `
  build/messageAllocationBenchmarkSamples.csv `
  build/messageAllocationBenchmarkSamplesRun2.csv `
  build/messageAllocationBenchmarkSamplesRun3.csv
```

Скрипт перезаписывает `results/messageAllocationBenchmark.png` и `results/messageAllocationBenchmarkSummary.csv`. Нужны Python с numpy и matplotlib. Сырые CSV в репозиторий не входят — их создаёт бенчмарк.
