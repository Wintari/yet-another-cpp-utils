# AGENTS.md

Это AGENTS.md пет-проекта `yet-another-cpp-utils`. Он действует в этом репозитории; прямые указания пользователя важнее.

## Что это

Один независимый пет-проект из хаба yet-another-pet-projects. Код, тесты, спецификации и решения живут вместе, в этом репозитории.

Стек: C++20, CMake ≥3.26. CMake-модуль — `cmake/cppUtils.cmake`; декларации под-библиотек — в корневом `CMakeLists.txt`; библиотеки — `libs/expected`, `libs/reflect` и `libs/staticHash` (namespace `yautils`).

Перед работой прочитай `README.md` (особенно раздел `## Checks`), релевантные спеки в `openspec/specs/` и активные changes в `openspec/changes/`.

## Правила

- Отвечай пользователю на языке его сообщения (обычно по-русски).
- Артефакты и документация — на русском; код, идентификаторы и commit messages — на английском.
- Имена — kebab-case. Change-id — `<verb>-<object>` (например, `add-rate-limit`); capability — локальное имя (`core`, `parser`).
- Не трогай секреты и не делай `git commit` / `git push` без явной просьбы пользователя.
- Все изменения в `main` — только через отдельную ветку и pull request (MR) с ревью пользователя. Не коммить напрямую в `main` и не мержить PR без явного согласия.
- Не добавляй зависимости без необходимости; если добавил — объясни, зачем.
- Исключения и RTTI запрещены: API и реализация — `noexcept`, без `throw`; библиотеки собираются с `-fno-exceptions -fno-rtti`.
- Имена: camelCase для функций, переменных, файлов и папок; CamelCase для типов; snake_case запрещён. Исключения для имён файлов/папок — только конвенционные (`CMakeLists.txt`, `README.md`, `AGENTS.md`, `.github/`, OpenSpec change-id, внешние skill-имена и устанавливаемые CMake package-файлы вроде `cpp_utils-config.cmake` / `cpp_utils-targets.cmake`). Шаблонные параметры — значащие (`ValueT`, `ErrorT`, не `T`/`E`). Логические операторы — `and`, `or`, `not`; `&&` только для rvalue-ссылок.
- Держи изменение в рамках этого репозитория: всё нужное для проекта должно быть здесь.

## OpenSpec

- **Порядок работы: spec → test → code.** Сначала зафиксируй требуемое поведение в спеке, затем добавь/обнови тест, и только потом код. Не начинать с реализации без спеки и теста.
- Мелкие правки без изменения поведения — напрямую, change не заводи.
- Нетривиальные изменения поведения — через свой OpenSpec-корень (`openspec/` этого репозитория):
  1. `/openspec-explore` — если идея или требования неясны.
  2. `/openspec-propose <change-id>` — proposal, delta-спеки, design, tasks. Код на этом шаге не меняется.
  3. Покажи пользователю план и дождись согласия; правки плана — `/openspec-update-change <change-id>`.
  4. `/openspec-apply-change <change-id>` — иди по `tasks.md`, отмечай чекбоксы; отклоняться от спеки без обновления change нельзя.
  5. Проверки → `/openspec-verify-change <change-id>` → `/openspec-archive-change <change-id>`.
- `openspec validate --all` должен проходить; после архивации — тоже.
- Постоянная спека — `openspec/specs/<capability>/spec.md`; `design.md` живёт только в change.
- Скиллы `.agents/skills/openspec-*` сгенерированы: не правь их вручную; обновление — `openspec update`.

## Перед ответом «готово»

1. Пройдены проверки из `## Checks` README (или честно сказано, что их нет).
2. `openspec validate --all` проходит, если менялись спеки или change.
3. `git diff` просмотрен; лишние файлы не затронуты.
4. В ответе: что изменено, чем проверено, что осталось открытым.
