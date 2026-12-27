# Decision Log
Единый реестр всех открытых вопросов и принятых решений проекта microclimate-iot.

## Как пользоваться
- **OPEN** — вопрос не решён, требует проработки
- **DECIDED** — решение принято, см. ссылку на ADR
- **IMPLEMENTED** — решение внедрено в схему/код/BOM
- **REVIEWED** — проверено аудитором, замечаний нет

## Открытые вопросы (OPEN)

| ID | Вопрос | Приоритет | Ответственный | Ссылка на ADR | Дата создания | Дедлайн |
|---|---|---|---|---|---|---|
| ARCH-01 | Выбор центрального контроллера (MCU) для P1 (**DECIDED**, см. ниже) | High | system-architect | [ADR-001](architecture/ADR-001.md) | 2026-12-26 | — |
| ARCH-02 | Архитектура P2: расширители vs отдельный МК (**DECIDED**, см. ниже) | High | system-architect | [ADR-003](architecture/ADR-003.md) | 2026-12-26 | — |
| ARCH-03 | Протокол связи между P1 и внешними устройствами (**DECIDED**, см. ниже) | High | system-architect | [ADR-003](architecture/ADR-003.md) | 2026-12-26 | — |
| ARCH-04 | Протокол передачи телеметрии во внешний мир (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-05 | Стратегия автономной работы при потере связи (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| HW-01 | Количество и типы дискретных выходов на P2 | Medium | circuit-engineer | — | 2026-12-26 | — |
| HW-02 | Типы аналоговых входов (NTC/PT1000/универсальные) | Medium | circuit-engineer | — | 2026-12-26 | — |
| HW-03 | Поведение выходов при сбросе/зависании МК | High | circuit-engineer | — | 2026-12-26 | — |
| PWR-01 | Топология резервирования питания (АКБ/ИБП/сетевой) (**DECIDED**, см. ниже) | High | circuit-engineer | [ADR-006](architecture/ADR-006.md) | 2026-12-26 | — |
| PWR-02 | Напряжение шины питания (12 В / 24 В / смешанное) (**DECIDED**, см. ниже) | Medium | circuit-engineer | [ADR-006](architecture/ADR-006.md) | 2026-12-26 | — |
| FW-01 | Среда разработки прошивки (PlatformIO/ESP-IDF/Arduino) | Medium | system-architect | — | 2026-12-26 | — |
| ARCH-06 | Интерфейс недорогих датчиков (аналог 3,3 В / RS-485 / беспроводные узлы) (**DECIDED**, см. ниже) | High | system-architect | [ADR-005](architecture/ADR-005.md) | 2026-12-26 | — |
| ARCH-07 | Расчётный диапазон температур (**DECIDED**, см. ниже) | High | system-architect | [ADR-002](architecture/ADR-002.md) | 2026-12-26 | — |
| ARCH-08 | Россия: удалённый канал вместо Telegram и сервер (**DECIDED**, см. ниже) | High | system-architect | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-09 | Нужен ли RS-485 и сколько портов (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-005](architecture/ADR-005.md) | 2026-12-26 | — |

## Принятые решения (DECIDED)

| ID | Решение | Статус | Ссылка на ADR | Дата принятия | Внедрено в |
|---|---|---|---|---|---|
| ARCH-01 | MCU P1: ESP32-S3-WROOM-1U-N16R2 | DECIDED | [ADR-001](architecture/ADR-001.md) | 2026-12-26 | — |
| ARCH-07 | Диапазон −10…+70 °C | DECIDED | [ADR-002](architecture/ADR-002.md) | 2026-12-26 | — |
| ARCH-02 | P2 без своего МК | DECIDED | [ADR-003](architecture/ADR-003.md) | 2026-12-26 | — |
| ARCH-04 | Внешней телеметрии нет, локальный веб | DECIDED | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-05 | Вся логика и часы в P1 | DECIDED | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-06 | Интерфейсы датчиков для линий до 30 м | DECIDED | [ADR-005](architecture/ADR-005.md) | 2026-12-26 | — |
| ARCH-08 | Удалённого канала нет | DECIDED | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-09 | RS-485: 2 порта по матрице | DECIDED | [ADR-005](architecture/ADR-005.md) | 2026-12-26 | — |
| PWR-01 | АВР и батарея на SGR.PWR | DECIDED | [ADR-006](architecture/ADR-006.md) | 2026-12-26 | — |
| PWR-02 | Шина 24 В | DECIDED | [ADR-006](architecture/ADR-006.md) | 2026-12-26 | — |
| ARCH-03 | SGR.DRIVE отдельной платой, RS-485 Modbus RTU | DECIDED | [ADR-003](architecture/ADR-003.md) | 2026-12-26 | — |

## Статус модулей

| Модуль | Стадия | Последний коммит | Ответственный | Примечание |
|---|---|---|---|---|
| P1 (SGR.CPU) | Инициализация | — | system-architect | Можно начинать спецификацию платы |
| P2 (SGR.OPT) | Инициализация | — | system-architect | ARCH-02 решён ([ADR-003](architecture/ADR-003.md)) |
| SGR.PWR | Инициализация | — | circuit-engineer | PWR-01 решён; открыта батарея (DEC-023) |
| SGR.DRIVE | Инициализация | — | system-architect | ARCH-03 решён; нужна карта регистров |
| Firmware | Не начато | — | — | Ждёт FW-01 |

## Быстрые ссылки
- [ADR-001](architecture/ADR-001.md) — выбор MCU
- [ADR-002](architecture/ADR-002.md) — диапазон температур
- [ADR-003](architecture/ADR-003.md) — P2 и приводы
- [ADR-004](architecture/ADR-004.md) — связь
- [ADR-005](architecture/ADR-005.md) — датчики
- [ADR-006](architecture/ADR-006.md) — питание
- [SYSTEM](architecture/SYSTEM.md) — обзор архитектуры
- [DECISION_BASE](DECISION_BASE.md) — база решений
- [FUNC-001](requirements/FUNC-001.md) — автономное управление
- [PROJECT_RULES](../PROJECT_RULES.md) — правила проекта
