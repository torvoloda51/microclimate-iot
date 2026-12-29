# База решений и совместимости
Реестр всех вопросов, решений и их статусов проекта microclimate-iot (SGR v3).

## Статусы
| Статус | Смысл |
|---|---|
| **РЕШЕНО** | Решение принято, зафиксировано |
| **ОТКРЫТО** | Вопрос требует проработки |
| **ПРЕДЛОЖЕНИЕ** | Есть вариант решения, требует утверждения |
| **ОТЛОЖЕНО** | Вернуться позже |
| **КОНФЛИКТ** | Противоречие между решениями, требует разрешения |
| **НОВЫЙ ВОПРОС** | Выявлен, требует классификации |

## Реестр решений
| ID | Статус | Группа | Вопрос | Решение | Ответственный | Связь с docs |
|---|---|---|---|---|---|---|
| DEC-001 | РЕШЕНО | 1000 Платформа | Позиционирование и логика модульности | Универсальная модульная платформа SGR. Одиночная SGR.CPU работает автономно, с SGR.OPT добавляются расширенные опции | system-architect | [SYSTEM](https://www.google.com/search?q=architecture%2FSYSTEM.md) |
| DEC-002 | РЕШЕНО | 1000 Платформа | Наследие | Новое устройство, готовых схем и прошивки нет (владелец) | system-architect | [ADR-001](https://www.google.com/search?q=architecture%2FADR-001.md) |
| DEC-003 | РЕШЕНО | 1000 Платформа | Пользователь и стадия | Дачники; пилот без сертификации; недорогие датчики; объём партии не определён; сборка и продажа в России (владелец) | system-architect | [NFUNC-002](https://www.google.com/search?q=requirements%2FNFUNC-002.md) |
| DEC-004 | РЕШЕНО | 1000 Платформа | Размещение модулей | P1, P2 и остальные всегда в одном шкафу (владелец) | system-architect | [SYSTEM](https://www.google.com/search?q=architecture%2FSYSTEM.md) |
| DEC-005 | РЕШЕНО | 2000 Ядро | MCU для P1 | Один ESP32-S3-WROOM-1U-N16R2 | system-architect | [ADR-001](https://www.google.com/search?q=architecture%2FADR-001.md) |
| DEC-006 | РЕШЕНО | 6000 Прошивка | Кто пишет прошивку | Команда проекта (владелец) | system-architect | [NFUNC-002](https://www.google.com/search?q=requirements%2FNFUNC-002.md) |
| DEC-007 | РЕШЕНО | 7000 Связь | Интерфейс управления | Только локальный веб (роутер или точка доступа P1); Telegram отложен | system-architect | [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) |
| DEC-008 | РЕШЕНО | 7000 Связь | Антенна и шкаф | Выносная антенна; шкаф металл или пластик (владелец) | system-architect | [NFUNC-001](https://www.google.com/search?q=requirements%2FNFUNC-001.md) |
| DEC-009 | ОТЛОЖЕНО | 8000 Аварии | Зимний режим | Пока не закладывается (владелец) | system-architect | [FUNC-003](https://www.google.com/search?q=requirements%2FFUNC-003.md) |
| DEC-010 | РЕШЕНО | 3000 Опции | Архитектура P2 | Без своего МК, логика в P1 | system-architect | [ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md) |
| DEC-011 | ОТЛОЖЕНО | 8000 Аварии | Поведение выходов при сбое (Fail-Safe) | Пересмотреть, когда будут понятнее логика и схема (владелец, 2026-12-27). Черновое предложение: аппаратный запрет от внешнего WDT ≤ 5 с | circuit-engineer | [FUNC-003](https://www.google.com/search?q=requirements%2FFUNC-003.md) |
| DEC-012 | РЕШЕНО | 2000 Ядро | Диапазон температур | −10…+70 °C (владелец); допущение: внутри шкафа. БП и аккумулятор проверить в PWR-01 | system-architect | [ADR-002](https://www.google.com/search?q=architecture%2FADR-002.md) |
| DEC-013 | РЕШЕНО | 4000 Порты | Датчики при линиях до 30 м | Контакт, импульсы, RS-485, 1-Wire, 4–20 мА; входы 3,3 В и I²C не добавляются | system-architect | [ADR-005](https://www.google.com/search?q=architecture%2FADR-005.md) |
| DEC-014 | РЕШЕНО | 4000 Порты | RS-485 | Нужен: минимум 2 порта по матрице (датчики, DRIVE); при совмещении сценариев учесть также котёл | system-architect | [ADR-005](https://www.google.com/search?q=architecture%2FADR-005.md) |
| DEC-015 | РЕШЕНО | 7000 Связь | Удалённый доступ | Нет сервера, нет удалённого доступа (владелец) | system-architect | [ADR-004](https://www.google.com/search?q=architecture%2FADR-004.md) |
| DEC-016 | РЕШЕНО | 9000 Процесс | Статусы в каталогах против DEC-002 | Записи «УТВЕРЖДЕНО, проверено на стенде» и ссылки на старое `DRIVE R0` / `STM32G071` скопированы из предыдущего проекта — удалены из [GREENHOUSE\_SENSORS](https://www.google.com/search?q=sensors%2FGREENHOUSE_SENSORS.md) (владелец, 2026-12-27) | system-architect | [GREENHOUSE\_SENSORS](https://www.google.com/search?q=sensors%2FGREENHOUSE_SENSORS.md) |
| DEC-017 | ОТЛОЖЕНО | 6000 Прошивка | Фреймворк | Решать после определения входов и выходов (владелец, 2026-12-27). Рекомендация: ESP-IDF | system-architect | [ADR-001](https://www.google.com/search?q=architecture%2FADR-001.md) |
| DEC-018 | РЕШЕНО | 4000 Порты | Ethernet (W5500) на P1 | Всегда устанавливается и запитывается (не опция / не DNP) (владелец, 2026-12-27) | system-architect | [PORTS\_MATRIX](https://www.google.com/search?q=hardware%2FPORTS_MATRIX.md) |
| DEC-019 | РЕШЕНО | 1000 Платформа | Рынок и сборка | Россия (владелец) | system-architect | [NFUNC-002](https://www.google.com/search?q=requirements%2FNFUNC-002.md) |
| DEC-020 | РЕШЕНО | 9000 Процесс | Документы для продажи в РФ | Не оформляются (владелец). Риск: продажа без деклараций нарушает закон (КоАП 14.45) | system-architect | [NFUNC-002](https://www.google.com/search?q=requirements%2FNFUNC-002.md) |
| DEC-021 | РЕШЕНО | 5000 Питание | Напряжение | 24 В (владелец) | circuit-engineer | [ADR-006](https://www.google.com/search?q=architecture%2FADR-006.md) |
| DEC-022 | РЕШЕНО | 5000 Питание | Бесперебойность | SGR.PWR: АВР и батарея (владелец) | circuit-engineer | [ADR-006](https://www.google.com/search?q=architecture%2FADR-006.md) |
| DEC-023 | ОТКРЫТО | 5000 Питание | Батарея и режим работы от АКБ | От АКБ продолжается полноценная работа всего оборудования (владелец, 2026-12-27). Тип, ёмкость и логику энергосбережения определить после расчёта токов всех нагрузок в −10…+70 °C | circuit-engineer | [FUNC-004](https://www.google.com/search?q=requirements%2FFUNC-004.md) |
| DEC-024 | РЕШЕНО | 1000 Платформа | Первый этап и форточки | Огород на P1; форточки до 4 в конфигурации P1 + P2 (владелец) | system-architect | [ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md) |
| DEC-025 | ОТЛОЖЕНО | 3000 Опции | Силовая часть приводов (`SGR.DRIVE`) | Архитектура: отдельная плата по RS-485 Modbus RTU ([ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md)). Конкретная схемотехника и карта регистров отложены до выбора приводов/доводчиков форточек (владелец, 2026-12-27) | system-architect | [ADR-003](https://www.google.com/search?q=architecture%2FADR-003.md) |
| DEC-026 | РЕШЕНО | 9000 Процесс | Цены и датчики | Владелец решает с bom-selector | bom-selector | [NFUNC-002](https://www.google.com/search?q=requirements%2FNFUNC-002.md) |
| DEC-027 | РЕШЕНО | 1000 Платформа | Разделение сценариев | Огород, теплица и отопление проектируются как отдельные сценарии; совмещение позже (владелец, 2026-12-27) | system-architect | [SYSTEM](https://www.google.com/search?q=architecture%2FSYSTEM.md) |
| DEC-028 | РЕШЕНО | 4000 Порты | Общие погодные датчики | Уличная температура, дождь, ветер, освещённость считаются общими и не дублируются между сценариями (владелец, 2026-12-27) | system-architect | [WEATHER\_SENSORS](https://www.google.com/search?q=sensors%2FWEATHER_SENSORS.md) |
| DEC-029 | РЕШЕНО | 4000 Порты | Требования к датчикам огорода | Рассматривать все 3 источника воды (бочка / водопровод / скважина) для оценки макс. I/O; 4 зоны полива (отдельный зонд почвы в каждой); 1 общий датчик протока F1 (приоритет — факт протока, особенно на самотёке) (владелец, 2026-12-27) | system-architect | [GARDEN\_SENSORS](https://www.google.com/search?q=sensors%2FGARDEN_SENSORS.md) |
| DEC-030 | РЕШЕНО | 4000 Порты | Требования к датчикам теплицы | Теплица всегда на P1 + P2 (максимум функций): 2–3 точки T/RH воздуха (доп. точки — DS18B20), до 2 зондов почвы, заложить CO₂, освещённость, датчик двери, досветку, туман, обогрев, до 4 форточек (владелец, 2026-12-27) | system-architect | [GREENHOUSE\_SENSORS](https://www.google.com/search?q=sensors%2FGREENHOUSE_SENSORS.md) |
| DEC-031 | РЕШЕНО | 4000 Порты | Контуры, датчики и котёл (отопление) | Принято архитектором по поручению владельца (2026-12-27): 3 контура + бойлер ГВС; база — NTC 10 кОм B3950 (−40…+110 °C), опция PT1000 для высоких температур; управление котлом: сухой контакт + RS-485 Modbus RTU (OpenTherm/eBus несовместимы напрямую, нужен шлюз) | system-architect | [HEATING\_SENSORS](https://www.google.com/search?q=sensors%2FHEATING_SENSORS.md) |
| DEC-032 | ОТКРЫТО | 4000 Порты | Дефицит DI в огороде (9 vs 8 на P1) | При одновременном учёте F1 + L1–L4 + сухой ход + дождь + ветер + протечка требуется 9 DI, на P1 в `PORTS_MATRIX` только 8. Закрыть после подбора датчиков: расширить DI на P1 или перевести часть сигналов | circuit-engineer | [GARDEN\_SENSORS](https://www.google.com/search?q=sensors%2FGARDEN_SENSORS.md) |
| DEC-033 | ОТКРЫТО | 4000 Порты | Дефицит AI термо в отоплении (5–6 vs 4 на P1+P2) | Подача/обратка котла (2) + 3 контура (3) + ГВС (1) = 6 каналов против 4 `AI термо` (2+2). Закрыть: перевести ГВС/доп. линии на 1-Wire DS18B20 или добавить `AI термо` на P2 | circuit-engineer | [HEATING\_SENSORS](https://www.google.com/search?q=sensors%2FHEATING_SENSORS.md) |
| DEC-034 | ОТКРЫТО | 4000 Порты | Единая скорость/адресация RS-485 | При объединении датчиков (4800 8N1 у CWT) с котлом и `SGR.DRIVE` проверить число портов RS-485 (сейчас 2 на P1) и единые параметры шины Modbus RTU | circuit-engineer | [ADR-005](https://www.google.com/search?q=architecture%2FADR-005.md) |

## Группы вопросов
- **1000** — Платформа и границы
- **2000** — Аппаратное ядро (SGR.CPU)
- **3000** — Плата опций (SGR.OPT)
- **4000** — Порты и интерфейсы
- **5000** — Питание и резерв
- **6000** — Прошивка, логика и профили
- **7000** — Связь, Web и Telegram
- **8000** — Аварии и Fail-Safe
- **9000** — Организация и процесс ИИ

## Правила ведения
1. Архитектор создаёт запись при выявлении вопроса или принятии решения.
2. Статус меняется по мере проработки: НОВЫЙ ВОПРОС → ПРЕДЛОЖЕНИЕ → РЕШЕНО.
3. Каждое решение ссылается на файл в docs/ (ADR, спецификация, интерфейс).
4. Ответственный — роль, которая принимает решение (system-architect, circuit-engineer, bom-selector).
5. Конфликты требуют отдельного ADR для разрешения.
