# Decision Log
Единый реестр всех открытых вопросов и принятых решений проекта microclimate-iot.

## Как пользоваться
- **OPEN** — вопрос не решён, требует проработки
- **DECIDED** — решение принято, см. ссылку на ADR или базу решений
- **IMPLEMENTED** — решение внедрено в схему/код/BOM
- **REVIEWED** — проверено аудитором, замечаний нет

## Открытые вопросы (OPEN)

| ID | Вопрос | Приоритет | Ответственный | Ссылка | Дата создания | Дедлайн |
|---|---|---|---|---|---|---|
| ARCH-01 | Выбор центрального контроллера (MCU) для P1 (**DECIDED**, см. ниже) | High | system-architect | [ADR-001](https://www.google.com/search?q=architecture%2FADR-001.md) | 2026-12-26 | — |
| ARCH-02 | Архитектура P2: расширители vs отдельный МК (**DECIDED**, см. ниже) | High | system-architect | [ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md) | 2026-12-26 | — |
| ARCH-03 | Протокол связи между P1 и внешними устройствами (**DECIDED**, см. ниже) | High | system-architect | [ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md) | 2026-12-26 | — |
| ARCH-04 | Протокол передачи телеметрии во внешний мир (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) | 2026-12-26 | — |
| ARCH-05 | Стратегия автономной работы при потере связи (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) | 2026-12-26 | — |
| HW-01 | Точное количество и типы DI/DO на P1 и P2 (решать после подбора датчиков; дефицит DI в огороде 9 vs 8) | High | circuit-engineer | [DECISION\_BASE](https://www.google.com/search?q=DECISION_BASE.md) | 2026-12-26 | — |
| HW-02 | Типы аналоговых входов: база NTC 10 кОм; проверить опцию PT1000 на P2 и дефицит AI термо (5–6 vs 4) | Medium | circuit-engineer | [HEATING\_SENSORS](https://www.google.com/search?q=sensors%2FHEATING_SENSORS.md) | 2026-12-26 | — |
| HW-03 | Поведение выходов при сбросе/зависании МК (Fail-Safe, отложено до ясности логики и схемы; DEC-011) | High | circuit-engineer | [DECISION\_BASE](https://www.google.com/search?q=DECISION_BASE.md) | 2026-12-26 | — |
| PWR-01 | Топология резервирования питания (АКБ/ИБП/сетевой) (**DECIDED**, см. ниже) | High | circuit-engineer | [ADR-006](https://www.google.com/search?q=architecture%2FADR-006.md) | 2026-12-26 | — |
| PWR-02 | Напряжение шины питания (12 В / 24 В / смешанное) (**DECIDED**, см. ниже) | Medium | circuit-engineer | [ADR-006](https://www.google.com/search?q=architecture%2FADR-006.md) | 2026-12-26 | — |
| PWR-03 | Тип, ёмкость АКБ и логика энергосбережения (после расчёта токов всех нагрузок; DEC-023) | High | circuit-engineer | [DECISION\_BASE](https://www.google.com/search?q=DECISION_BASE.md) | 2026-12-27 | — |
| FW-01 | Среда разработки прошивки (PlatformIO/ESP-IDF/Arduino) — отложено до фиксации входов/выходов (DEC-017) | Medium | system-architect | [DECISION\_BASE](https://www.google.com/search?q=DECISION_BASE.md) | 2026-12-26 | — |
| ARCH-06 | Интерфейс недорогих датчиков (аналог 3,3 В / RS-485 / беспроводные узлы) (**DECIDED**, см. ниже) | High | system-architect | [ADR-005](https://www.google.com/search?q=architecture%2FADR-005.md) | 2026-12-26 | — |
| ARCH-07 | Расчётный диапазон температур (**DECIDED**, см. ниже) | High | system-architect | [ADR-002](https://www.google.com/search?q=architecture%2FADR-002.md) | 2026-12-26 | — |
| ARCH-08 | Россия: удалённый канал вместо Telegram и сервер (**DECIDED**, см. ниже) | High | system-architect | [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) | 2026-12-26 | — |
| ARCH-09 | Нужен ли RS-485 и сколько портов (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-005](https://www.google.com/search?q=architecture%2FADR-005.md) | 2026-12-26 | — |
| DRIVE-01 | Выбор конкретных приводов/доводчиков форточек (после этого проектируется SGR.DRIVE и карта регистров) | High | bom-selector | [GREENHOUSE\_SENSORS](https://www.google.com/search?q=sensors%2FGREENHOUSE_SENSORS.md) | 2026-12-27 | — |

## Принятые решения (DECIDED)

| ID | Решение | Статус | Ссылка | Дата принятия | Внедрено в |
|---|---|---|---|---|---|
| ARCH-01 | MCU P1: ESP32-S3-WROOM-1U-N16R2 | DECIDED | [ADR-001](https://www.google.com/search?q=architecture%2FADR-001.md) | 2026-12-26 | — |
| ARCH-07 | Диапазон −10…+70 °C | DECIDED | [ADR-002](https://www.google.com/search?q=architecture%2FADR-002.md) | 2026-12-26 | — |
| ARCH-02 | P2 без своего МК | DECIDED | [ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md) | 2026-12-26 | — |
| ARCH-04 | Внешней телеметрии нет, локальный веб | DECIDED | [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) | 2026-12-26 | — |
| ARCH-05 | Вся логика и часы в P1 | DECIDED | [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) | 2026-12-26 | — |
| ARCH-06 | Интерфейсы датчиков для линий до 30 м | DECIDED | [ADR-005](https://www.google.com/search?q=architecture%2FADR-005.md) | 2026-12-26 | — |
| ARCH-08 | Удалённого канала нет | DECIDED | [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) | 2026-12-26 | — |
| ARCH-09 | RS-485: минимум 2 порта (датчики, DRIVE); для котла также предусмотрен RS-485 | DECIDED | [ADR-005](https://www.google.com/search?q=architecture%2FADR-005.md) | 2026-12-26 | — |
| PWR-01 | АВР и батарея на SGR.PWR | DECIDED | [ADR-006](https://www.google.com/search?q=architecture%2FADR-006.md) | 2026-12-26 | — |
| PWR-02 | Шина 24 В | DECIDED | [ADR-006](https://www.google.com/search?q=architecture%2FADR-006.md) | 2026-12-26 | — |
| ARCH-03 | SGR.DRIVE отдельной платой, RS-485 Modbus RTU | DECIDED | [ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md) | 2026-12-26 | — |
| DEC-016 | Удалены ошибочные записи «УТВЕРЖДЕНО, проверено на стенде» и ссылки на старое железо из прошлого проекта | DECIDED | [GREENHOUSE\_SENSORS](https://www.google.com/search?q=sensors%2FGREENHOUSE_SENSORS.md) | 2026-12-27 | `docs/sensors/` |
| DEC-018 | Ethernet (W5500) на P1 всегда устанавливается и запитывается (не DNP) | DECIDED | [DECISION\_BASE](https://www.google.com/search?q=DECISION_BASE.md) | 2026-12-27 | — |
| DEC-027 | Огород, теплица и отопление проектируются как отдельные сценарии; совмещение позже | DECIDED | [DECISION\_BASE](https://www.google.com/search?q=DECISION_BASE.md) | 2026-12-27 | `docs/sensors/` |
| DEC-028 | Погодные датчики (уличная T, дождь, ветер, освещённость) общие и не дублируются | DECIDED | [WEATHER\_SENSORS](https://www.google.com/search?q=sensors%2FWEATHER_SENSORS.md) | 2026-12-27 | `docs/sensors/` |
| DEC-029 | Огород: считаем максимум входов по всем 3 источникам воды (бочка/водопровод/скважина), 4 зоны (по 1 зонду почвы), 1 общий датчик протока F1 | DECIDED | [GARDEN\_SENSORS](https://www.google.com/search?q=sensors%2FGARDEN_SENSORS.md) | 2026-12-27 | `docs/sensors/` |
| DEC-030 | Теплица (P1+P2): 2–3 точки T/RH воздуха, до 2 зондов почвы, заложены CO2, освещённость, дверь, досветка, туман, обогрев | DECIDED | [GREENHOUSE\_SENSORS](https://www.google.com/search?q=sensors%2FGREENHOUSE_SENSORS.md) | 2026-12-27 | `docs/sensors/` |
| DEC-031 | Отопление: 3 контура + бойлер ГВС; база NTC 10 кОм B3950 (опция PT1000); котёл: сухой контакт + RS-485 | DECIDED | [HEATING\_SENSORS](https://www.google.com/search?q=sensors%2FHEATING_SENSORS.md) | 2026-12-27 | `docs/sensors/` |

## Статус модулей

| Модуль | Стадия | Последний коммит | Ответственный | Примечание |
|---|---|---|---|---|
| P1 (SGR.CPU) | Сбор требований к I/O | — | system-architect | Ethernet W5500 обязателен; ждём подбор датчиков для фиксации числа DI/DO/AI |
| P2 (SGR.OPT) | Сбор требований к I/O | — | system-architect | ARCH-02 решён ([ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md)); нужно уточнить кол-во AI термо и DO |
| SGR.PWR | Инициализация | — | circuit-engineer | От АКБ работает вся система; тип/ёмкость после расчёта токов (PWR-03) |
| SGR.DRIVE | Отложено | — | bom-selector | Ждём выбор приводов форточек (DRIVE-01) |
| Firmware | Не начато | — | — | Ждёт FW-01 и фиксации I/O |

## Быстрые ссылки
- [ADR-001](https://www.google.com/search?q=architecture%2FADR-001.md) — выбор MCU
- [ADR-002](https://www.google.com/search?q=architecture%2FADR-002.md) — диапазон температур
- [ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md) — P2 и приводы
- [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) — связь
- [ADR-005](https://www.google.com/search?q=architecture%2FADR-005.md) — датчики
- [ADR-006](https://www.google.com/search?q=architecture%2FADR-006.md) — питание
- [SYSTEM](https://www.google.com/search?q=architecture%2FSYSTEM.md) — обзор архитектуры
- [DECISION\_BASE](https://www.google.com/search?q=DECISION_BASE.md) — база решений
- [WEATHER\_SENSORS](https://www.google.com/search?q=sensors%2FWEATHER_SENSORS.md) — общие погодные датчики
- [GARDEN\_SENSORS](https://www.google.com/search?q=sensors%2FGARDEN_SENSORS.md) — датчики огорода
- [GREENHOUSE\_SENSORS](https://www.google.com/search?q=sensors%2FGREENHOUSE_SENSORS.md) — датчики теплицы
- [HEATING\_SENSORS](https://www.google.com/search?q=sensors%2FHEATING_SENSORS.md) — датчики отопления
- [FUNC-001](https://www.google.com/search?q=requirements%2FFUNC-001.md) — автономное управление
- [PROJECT\_RULES](https://www.google.com/search?q=..%2FPROJECT_RULES.md) — правила проекта
