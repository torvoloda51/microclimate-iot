# PROJECT_RULES.md
Конституция проекта microclimate-iot. Все роли обязаны соблюдать.

## Формат данных
- Все документы — markdown (.md)
- Один файл = одна тема (не смешивать требования и решения)
- Именование: TYPE-NNN.md (ADR-001, FUNC-001, AUDIT-001)
- Заголовки: # для названия, ## для разделов, ### для подразделов
- Таблицы для сравнений и спецификаций
- Код в блоках ```lang (c, cpp, ini, python)
- Ссылки на другие файлы через относительные пути: [ADR-001](architecture/ADR-001.md)

## Структура проекта

microclimate-iot/
├── README.md                    # Паспорт проекта (что, зачем, как читать)
├── PROJECT_RULES.md             # Этот файл: правила, структура, карта артефактов
├── docs/
│   ├── requirements/            # Требования
│   │   ├── FUNC-NNN.md          # Функциональное требование
│   │   └── NFUNC-NNN.md         # Нефункциональное требование
│   ├── architecture/            # Архитектурные решения
│   │   ├── ADR-NNN.md           # Architectural Decision Record
│   │   └── SYSTEM.md            # Обзор архитектуры системы
│   ├── interfaces/              # Контракты между модулями
│   │   └── <PROTOCOL>.md        # Протокол (MODBUS.md, MQTT.md, TELEMETRY.md)
│   ├── hardware/                # Требования к железу (от circuit-engineer)
│   │   └── <PLATE>_SPECS.md     # Спецификация платы (P1_SPECS.md, P2_SPECS.md)
│   ├── BOM/                     # Спецификации компонентов (от bom-selector)
│   │   └── <PLATE>_BOM.md       # BOM для платы (P1_BOM.md)
│   ├── AUDIT/                   # Отчёты проверок (от engineering-auditor)
│   │   └── AUDIT-NNN.md         # Отчёт аудита
│   ├── tests/                   # Критерии приёмки
│   │   ├── ACCEPTANCE.md        # План приёмки системы
│   │   └── PROTO-NNN.md         # Протокол стенда или испытания (от firmware)
│   └── DECISION_LOG.md          # Единый реестр решений и открытых вопросов
├── hardware/                    # KiCad проекты (от circuit-engineer)
│   ├── SGR.CPU/
│   ├── SGR.OPT/
│   ├── SGR.PWR/
│   └── SGR.DRIVE/
├── firmware/                    # Прошивка (от firmware-разработчика)
│   ├── main/                    # Проект ESP-IDF (ADR-009)
│   ├── components/
│   ├── tests/
│   ├── sdkconfig.defaults
│   └── CMakeLists.txt
└── tests/                       # Интеграционные тесты

## Карта артефактов
Точные пути выходных файлов для каждой роли. Агент обязан соблюдать.

### system-architect
| Задача | Путь | Пример имени |
|---|---|---|
| Архитектурное решение | `docs/architecture/ADR-NNN.md` | `docs/architecture/ADR-001.md` |
| Обзор системы | `docs/architecture/SYSTEM.md` | — |
| Контракт интерфейса | `docs/interfaces/<PROTOCOL>.md` | `docs/interfaces/MODBUS.md` |
| Функциональное требование | `docs/requirements/FUNC-NNN.md` | `docs/requirements/FUNC-001.md` |
| Нефункциональное требование | `docs/requirements/NFUNC-NNN.md` | `docs/requirements/NFUNC-001.md` |
| Обновление Decision Log | `docs/DECISION_LOG.md` | — |
| База решений | `docs/DECISION_BASE.md` | — |
| План приёмки | `docs/tests/ACCEPTANCE.md` | — |

### circuit-engineer
| Задача | Путь | Пример имени |
|---|---|---|
| Спецификация платы | `docs/hardware/<PLATE>_SPECS.md` | `docs/hardware/P1_SPECS.md` |
| Расчёты и обоснования | `docs/hardware/<PLATE>_CALC.md` | `docs/hardware/P1_CALC.md` |
| Требования к BOM | внутри `docs/hardware/<PLATE>_SPECS.md` раздел "Требования к BOM" | — |
| Паспорта и распиновка | `docs/hardware/DATASHEETS.md` | — |
| Матрица портов | `docs/hardware/PORTS_MATRIX.md` | — |
| Схема KiCad | `hardware/<PLATE>/` | `hardware/SGR.CPU/SGR.CPU.kicad_sch` |

### bom-selector
| Задача | Путь | Пример имени |
|---|---|---|
| Спецификация компонентов | `docs/BOM/<PLATE>_BOM.md` | `docs/BOM/P1_BOM.md` |
| Сравнение поставщиков | `docs/BOM/<PLATE>_VENDORS.md` | `docs/BOM/P1_VENDORS.md` |
| Каталог датчиков | `docs/sensors/<SCENARIO>_SENSORS.md` | `docs/sensors/GARDEN_SENSORS.md` |

### engineering-auditor
| Задача | Путь | Пример имени |
|---|---|---|
| Отчёт аудита | `docs/AUDIT/AUDIT-NNN.md` | `docs/AUDIT/AUDIT-001.md` |
| Замечание к конкретному файлу | внутри `docs/AUDIT/AUDIT-NNN.md` таблица "Замечания" | — |

### firmware
| Задача | Путь | Пример имени |
|---|---|---|
| Проект ESP-IDF и точка входа | `firmware/main/` | `firmware/main/app_main.c` |
| Компонент | `firmware/components/<имя>/` | `firmware/components/irrigation/` |
| Тесты логики на компьютере | `firmware/tests/` | `firmware/tests/test_irrigation.c` |
| Настройки сборки | `firmware/sdkconfig.defaults`, `firmware/CMakeLists.txt` | — |
| Протокол стенда или испытания | `docs/tests/PROTO-NNN.md` | `docs/tests/PROTO-001.md` |
| Статус проверки | `docs/tests/ACCEPTANCE.md`, только столбец «Статус» | — |

### Правила именования
- `NNN` — трёхзначный номер по порядку (001, 002, 003…)
- `<PLATE>` — имя платы: P1, P2, PWR, DRIVE
- `<PROTOCOL>` — имя протокола заглавными буквами: MODBUS, MQTT, TELEMETRY
- Все файлы — markdown (.md)
- Не создавать файлы вне этих путей без явного поручения

## Границы ответственности ролей

### system-architect
**Владеет:** docs/requirements/, docs/architecture/, docs/interfaces/, docs/tests/ACCEPTANCE.md, docs/DECISION_BASE.md
**Создаёт:** ADR, обзор системы, контракты интерфейсов, требования
**Не трогает:** hardware/, firmware/, docs/hardware/, docs/BOM/
**Отвечает за:** целостность системы, отсутствие противоречий между модулями

### circuit-engineer
**Владеет:** hardware/, docs/hardware/
**Создаёт:** схемы KiCad, расчёты, спецификации плат, требования к BOM
**Не трогает:** firmware/, docs/architecture/, docs/BOM/ (только читает требования)
**Отвечает за:** работоспособность схемы, соответствие требованиям

### bom-selector
**Владеет:** docs/BOM/
**Создаёт:** спецификации компонентов, сравнения, альтернативы, цены
**Не трогает:** hardware/ (схему не меняет), firmware/, docs/architecture/
**Отвечает за:** наличие, цену, совместимость компонентов

### engineering-auditor
**Владеет:** docs/AUDIT/
**Создаёт:** отчёты о проверках, замечания
**Не трогает:** ничего из исходников (только читает все файлы)
**Отвечает за:** поиск ошибок на стыках между ролями

### firmware
**Владеет:** firmware/, docs/tests/PROTO-NNN.md
**Создаёт:** код ESP-IDF ([ADR-009](docs/architecture/ADR-009.md)), тесты логики, протоколы стенда и испытаний
**Не трогает:** hardware/, docs/architecture/, docs/requirements/, docs/interfaces/, docs/hardware/, docs/BOM/, docs/AUDIT/. В ACCEPTANCE.md меняет только столбец «Статус»
**Отвечает за:** соответствие кода требованиям FUNC, ADR и разделу «Требования к прошивке» в P1_SPECS.md; закрытие кранов и запрет выходов при любой ошибке
**Обязательно:**
- логика полива — отдельный компонент без обращений к железу, проверяется тестами на компьютере
- числа и пороги брать из docs/, в коде рядом указывать документ. Значения нет в docs/ — вопрос OPEN в DECISION_LOG.md, а не своё число
- статус «ДА» ставить только со ссылкой на протокол: дата, номер платы, версия прошивки, приборы, результат
- пароли, токены и номера телефонов в репозиторий не записывать

## Правила создания документов

### ADR (Architectural Decision Record)
Формат: docs/architecture/ADR-NNN.md
Разделы:
- **Контекст:** проблема, ограничения, требования
- **Варианты:** A, B (минимум 2)
- **Выбор:** какой вариант и почему
- **Последствия:** что меняется в системе
- **Проверка:** как убедиться, что решение работает
- **Условия пересмотра:** когда нужно пересмотреть

### Требования
Формат: docs/requirements/FUNC-NNN.md или NFUNC-NNN.md
Разделы:
- **ID:** FUNC-001
- **Название:** короткое описание
- **Описание:** что система должна делать
- **Критерий приёмки:** как проверить, что требование выполнено
- **Приоритет:** Must / Should / Could / Won't

### Спецификации железа
Формат: docs/hardware/<PLATE>_SPECS.md
Разделы:
- **Назначение:** что делает плата
- **Питание:** напряжения, токи, режимы
- **Интерфейсы:** порты, протоколы, распиновка
- **Компоненты:** ключевые микросхемы (без BOM, только типы)
- **Требования к BOM:** критичные параметры для подборщика

### BOM
Формат: docs/BOM/<PLATE>_BOM.md
Разделы:
- **Техническая таблица:** позиция, MPN, назначение, количество, статус монтажа
- **Закупочная таблица:** продавец, SKU, цена, наличие, срок, ссылка

### Отчёт аудита
Формат: docs/AUDIT/AUDIT-NNN.md
Разделы:
- **Вердикт:** допустимо / допустимо с ограничениями / блокирующее нарушение / недостаточно данных
- **Замечания:** место, нарушение, доказательство, исправление, приоритет
- **Альтернативы:** вариант B для ключевых решений
- **План повторной проверки:** что и как проверить после исправления

## Правила взаимодействия ролей

1. **Последовательность:** architect → circuit-engineer → bom-selector → auditor. firmware работает параллельно: стенд и логика — сразу после требований, код платы — после допуска схемы
2. **Передача контекста:** каждая роль читает документы предыдущих через @file
3. **Запрет на правку чужих файлов:** circuit-engineer не меняет ADR, bom-selector не меняет схему
4. **Разрешение конфликтов:** если роль нашла ошибку в документе предыдущей — создаёт замечание в docs/AUDIT/, не правит сама
5. **Traceability:** каждое решение в ADR ссылается на требования (FUNC-NNN), каждое требование в спецификации железа ссылается на ADR

## Правила ведения Decision Log

1. **Кто обновляет:** любая роль при изменении статуса вопроса/решения.
2. **Когда обновлять:**
   - system-architect создаёт OPEN-XX при выявлении открытого вопроса
   - system-architect меняет OPEN → DECIDED при создании ADR
   - circuit-engineer меняет DECIDED → IMPLEMENTED при внесении в схему
   - firmware меняет DECIDED → IMPLEMENTED для решений о логике, когда код внесён и тест пройден
   - engineering-auditor меняет IMPLEMENTED → REVIEWED после проверки
3. **Формат обновления:** одна строка в таблице, не удалять старые записи.
4. **Проверка перед началом работы:** каждая роль читает docs/DECISION_LOG.md и смотрит статус своих вопросов.

## Правила именования веток git
- `arch/ADR-001` — работа архитектора
- `hw/p1-schema` — работа circuit-engineer
- `bom/p1` — работа bom-selector
- `audit/001` — работа auditor
- `fw/modbus` — работа firmware-разработчика

## Правила коммитов
Формат: `type(scope): краткое описание`
- `docs(arch): add ADR-001 for MCU selection`
- `hw(p1): add schematic v1`
- `bom(p1): initial BOM for P1`
- `audit(001): first audit report`
