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
| ARCH-01 | Выбор центрального контроллера (MCU) для P1 (**DECIDED**, см. ниже) | High | system-architect | [ADR-001](architecture/ADR-001.md) | 2026-12-26 | — |
| ARCH-02 | Архитектура P2: расширители vs отдельный МК (**DECIDED**, см. ниже) | High | system-architect | [ADR-003](architecture/ADR-003.md) | 2026-12-26 | — |
| ARCH-03 | Протокол связи между P1 и внешними устройствами (**DECIDED**, см. ниже) | High | system-architect | [ADR-003](architecture/ADR-003.md) | 2026-12-26 | — |
| ARCH-04 | Протокол передачи телеметрии во внешний мир (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-05 | Стратегия автономной работы при потере связи (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| HW-01 | По DEC-036 на каждой плате 8 DO. На P1 — 9 DI по DEC-032 (**DECIDED**, см. ниже) | High | circuit-engineer | [Матрица портов](hardware/PORTS_MATRIX.md) | 2026-12-26 | — |
| HW-02 | Измерительные входы, 2 + 4 NTC 10 кОм B3950 (**DECIDED**, см. ниже) | Medium | circuit-engineer | [Матрица портов](hardware/PORTS_MATRIX.md) | 2026-12-26 | — |
| HW-03 | Fail-Safe по `DEC-011` / `ADR-007` (**DECIDED**, см. ниже) | High | circuit-engineer | [ADR-007](architecture/ADR-007.md) · [INTERBOARD](interfaces/INTERBOARD.md) | 2026-12-26 | — |
| PWR-01 | Топология резервирования питания (**DECIDED**, см. ниже) | High | circuit-engineer | [ADR-006](architecture/ADR-006.md) | 2026-12-26 | — |
| PWR-02 | Напряжение шины питания (**DECIDED**, см. ниже) | Medium | circuit-engineer | [ADR-006](architecture/ADR-006.md) | 2026-12-26 | — |
| PWR-03 | Тип, ёмкость АКБ, инвертор 230 В под цель ≥ 8 ч (`ADR-010`). **OPEN** | High | circuit-engineer | [DECISION\_BASE](DECISION_BASE.md) · [PWR_CALC](hardware/PWR_CALC.md) | 2026-12-27 | — |
| FW-01 | Среда разработки прошивки (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-009](architecture/ADR-009.md) | 2026-12-26 | — |
| ARCH-06 | Интерфейс датчиков (**DECIDED**, см. ниже) | High | system-architect | [ADR-005](architecture/ADR-005.md) | 2026-12-26 | — |
| ARCH-07 | Расчётный диапазон температур (**DECIDED**, 30.12.2026: **`0…+70 °C`** внутри шкафа, датчики снаружи макс. +50 °C) | High | system-architect | [ADR-002](architecture/ADR-002.md) | 2026-12-26 | — |
| ARCH-08 | Удалённый канал в РФ (**DECIDED**, см. ниже) | High | system-architect | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-09 | RS-485 (**DECIDED**, см. ниже) | Medium | system-architect | [ADR-005](architecture/ADR-005.md) · [ADR-007](architecture/ADR-007.md) | 2026-12-26 | — |
| DRIVE-01 | Выбор приводов/доводчиков форточек | High | bom-selector | [GREENHOUSE\_SENSORS](sensors/GREENHOUSE_SENSORS.md) | 2026-12-27 | — |
| HW-04 | Электрические требования AO/UO по DEC-037 (**DECIDED**, см. ниже) | High | circuit-engineer | [Матрица](hardware/PORTS_MATRIX.md) · [Расчёт](hardware/PWR_CALC.md#dec-037) | 2026-12-29 | — |
| BOM-01 | Подбор узла 2 AO + 1 UO на P1 и P2 (**ЧАСТИЧНО ОБНОВЛЕНО 30.12.2026**: последний пересчёт цены в `рев. 2` — `AD5412` 1 130 ₽; в `рев. 3–4` файлов `P1_BOM`/`P2_BOM` исправлен корпус `TLP172AM` на `SO6 11-4M1S` и диапазон `0…+70 °C`) | High | bom-selector | [Задание](#bom-01) · [P1_BOM](BOM/P1_BOM.md) · [P2_BOM](BOM/P2_BOM.md) (рев. 5) | 2026-12-29 | — |
| DEC-034 | Согласование скоростей RS-485 и мост `SPI → 2× UART` | Medium | circuit-engineer | [MODBUS](interfaces/MODBUS.md) · [ADR-007](architecture/ADR-007.md) | 2026-12-27 | — |
| LOGIC-01 | Логика полива огорода (**DECIDED**, см. ниже) | High | владелец | [FUNC-005](requirements/FUNC-005.md) | 2026-12-29 | — |
| LOGIC-02 | Обычный режим теплицы | Medium | system-architect | [FUNC-006](requirements/FUNC-006.md) | 2026-12-29 | до схемы P2 |
| LOGIC-03 | Обычный режим отопления и твердотопливный котёл | Medium | system-architect | [FUNC-007](requirements/FUNC-007.md) | 2026-12-29 | до этапа «Отопление» |
| BOM-03 | Датчик давления воды не 4–20 мА (`DA110-10-RS` / `06-RS`, альт. `ОВЕН ПД100И-1х3-R`; запросить карту регистров Modbus) | Low | bom-selector | [FUNC-005](requirements/FUNC-005.md) · [P1_BOM](BOM/P1_BOM.md) | 2026-12-29 | — |
| NET-01 | Сервис контроля связи | Medium | владелец | [ADR-011](architecture/ADR-011.md) | 2026-12-29 | — |
| DEC-041 | Монтаж AO/UO на P1 для огорода (**DECIDED**, см. ниже) | Medium | владелец | [Матрица](hardware/PORTS_MATRIX.md) | 2026-12-29 | — |
| PWR-04 | Сигнал «нет сети» `MAINS_OK` (**DECIDED**, см. ниже) | Low | system-architect | [ADR-010](architecture/ADR-010.md) | 2026-12-29 | — |
| BOM-02 | Наличие в РФ и замены ключевых ИС P1 (**рев. 5 от 30.12.2026:** диапазон **`0…+70 °C`**; **подтверждены цены/наличие/PDF** `HR911105A` `190 ₽` 381 шт., `DS3231SN#T&R` `1 020 ₽` 506 шт. (`DS3231S` `3 380–3 470 ₽` отклонён), `TPS3808G01DBVR` `110 ₽` 1 041 шт. 2–3 дня; `PH9085` исключён, `SO6 11-4M1S` в `B2-03`. **Открыты:** MOQ строки `190 ₽` `HR911105A`, сверка PDF `SBVS050N`/`W5500`, цена `TPS4H000`, TI `TCA9539PWR`, розница `SMAJ33CA`/`W5500`, `TPS26611DDFR`, освежение `MCP4822`/`LM358B`, пассив/логика, DC-DC 24→5 В ≥3 А, пигтейл `U.FL→SMA-F`) | High | bom-selector | [P1_BOM](BOM/P1_BOM.md) (рев. 5) · [P2_BOM](BOM/P2_BOM.md) (рев. 5) · [Задания](#tasks) | 2026-12-29 | — |
| HW-05 | **OPEN** · 30.12.2026 подготовлена [сверка распиновки P1](#hw05); диапазон пересмотрен на **`0…+70 °C`**, подтверждён `HR911105A` (`190 ₽`) и `TPS3808G01DBVR` (`110 ₽`) | High | circuit-engineer | [Паспорта](hardware/DATASHEETS.md) · [Задания](#tasks) | 2026-12-29 | — |
| FW-02 | Стенд B-01…B-06 (`ESP32-S3` + `W5500`, `XCELL`/`A7670E`) | High | firmware | [ACCEPTANCE](tests/ACCEPTANCE.md) | 2026-12-29 | — |
| AUD-01 | Аудит P1 до схемы (выполнен 30.12.2026; повторная проверка после закрытия [таблицы](#gate-check) — **OPEN**) | High | engineering-auditor | [AUDIT-002](AUDIT/AUDIT-002.md) | 2026-12-29 | — |

## Принятые решения (DECIDED)

| ID | Решение | Статус | Ссылка | Дата принятия | Внедрено в |
|---|---|---|---|---|---|
| ARCH-01 | MCU P1: ESP32-S3-WROOM-1U-N16R2 | DECIDED | [ADR-001](architecture/ADR-001.md) | 2026-12-26 | `P1_BOM` (рев. 2–5) |
| ARCH-07 | **Обновлено 30.12.2026:** внутри шкафа **`0…+70 °C`** (убрать `−40…+85` / `−10…+70 °C`), датчики снаружи макс. +50 °C | DECIDED | [ADR-002](architecture/ADR-002.md) · [NFUNC-001](requirements/NFUNC-001.md) | 2026-12-26 / 2026-12-30 | `P1_BOM`, `P2_BOM` (рев. 4–5) |
| ARCH-02 | P2 без своего МК | DECIDED | [ADR-003](architecture/ADR-003.md) | 2026-12-26 | — |
| ARCH-04 | Внешней телеметрии нет, локальный веб *(уведомления — `DEC-044`)* | DECIDED | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-05 | Вся логика и часы в P1 | DECIDED | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-06 | Интерфейсы датчиков до 30 м | DECIDED | [ADR-005](architecture/ADR-005.md) | 2026-12-26 | — |
| ARCH-08 | Удалённого канала нет *(уведомления — `DEC-044`)* | DECIDED | [ADR-004](architecture/ADR-004.md) | 2026-12-26 | — |
| ARCH-09 | RS-485: 2 нативных, расширение мостом до 4 | DECIDED | [ADR-005](architecture/ADR-005.md) · [ADR-007](architecture/ADR-007.md) | 2026-12-29 | — |
| PWR-01 | АВР и батарея на SGR.PWR | DECIDED | [ADR-006](architecture/ADR-006.md) | 2026-12-26 | — |
| PWR-02 | Шина 24 В | DECIDED | [ADR-006](architecture/ADR-006.md) | 2026-12-26 | — |
| ARCH-03 | SGR.DRIVE отдельной платой, RS-485 Modbus RTU | DECIDED | [ADR-003](architecture/ADR-003.md) | 2026-12-26 | — |
| DEC-011 | Fail-Safe (5А) | DECIDED | [ADR-007](architecture/ADR-007.md) · [FUNC-003](requirements/FUNC-003.md) | 2026-12-29 | — |
| DEC-016 | Удалены ошибочные записи «УТВЕРЖДЕНО, проверено на стенде» | DECIDED | [GREENHOUSE\_SENSORS](sensors/GREENHOUSE_SENSORS.md) | 2026-12-27 | `docs/sensors/` |
| DEC-018 | Ethernet (W5500) на P1 всегда устанавливается | DECIDED | [DECISION\_BASE](DECISION_BASE.md) | 2026-12-27 | `P1_BOM` (рев. 2–5) |
| DEC-023 | ~~Полная работа от АКБ 8 ч~~ Заменено `DEC-042` | ЗАМЕНЕНО | [ADR-010](architecture/ADR-010.md) | 2026-12-29 | — |
| DEC-027 | Огород, теплица, отопление — отдельные сценарии | DECIDED | [DECISION\_BASE](DECISION_BASE.md) | 2026-12-27 | `docs/sensors/` |
| DEC-028 | Погодные датчики общие | DECIDED | [WEATHER\_SENSORS](sensors/weather_sensors.md) | 2026-12-27 | `docs/sensors/` |
| DEC-029 | Огород: 3 источника, 4 зоны, F1 | DECIDED | [GARDEN\_SENSORS](sensors/GARDEN_SENSORS.md) | 2026-12-27 | `docs/sensors/` |
| DEC-030 | Теплица (P1+P2) | DECIDED | [GREENHOUSE\_SENSORS](sensors/GREENHOUSE_SENSORS.md) | 2026-12-27 | `docs/sensors/` |
| DEC-031 | Отопление: 3 контура + ГВС | DECIDED | [HEATING\_SENSORS](sensors/HEATING_SENSORS.md) | 2026-12-27 | `docs/sensors/` |
| DEC-032 | P1: 9 DI | DECIDED | [Матрица](hardware/PORTS_MATRIX.md) | 2026-12-29 | — |
| DEC-033 | P2: 4 термовхода NTC | DECIDED | [Матрица](hardware/PORTS_MATRIX.md) | 2026-12-29 | — |
| DEC-035 | Стабилизированная ветвь 24 В DC на SGR.PWR | DECIDED | [PWR_CALC](hardware/PWR_CALC.md) | 2026-12-29 | — |
| DEC-036 | P1 и P2 по 8 транзисторных DO | DECIDED | [Матрица](hardware/PORTS_MATRIX.md) | 2026-12-29 | — |
| DEC-037 | На P1 и P2 по 2 AO + 1 UO | DECIDED | [Матрица](hardware/PORTS_MATRIX.md) | 2026-12-29 | `P1_BOM`, `P2_BOM` (рев. 2–5) |
| DEC-038 | Питание 24 В звездой | DECIDED | [ADR-007](architecture/ADR-007.md) | 2026-12-29 | — |
| DEC-039 | RS-485 на P1 | DECIDED | [ADR-007](architecture/ADR-007.md) | 2026-12-29 | — |
| HW-01 | DI / DO (`2 × TPS4H000`) | DECIDED | [P1_SPECS](hardware/P1_SPECS.md) · [P1_CALC](hardware/P1_CALC.md) | 2026-12-29 | `P1_CALC.md#ilim` |
| HW-02 | AI: MCP3208 + REF3030 | DECIDED | [P1_CALC](hardware/P1_CALC.md) | 2026-12-29 | — |
| HW-03 | Fail-Safe аппаратный | DECIDED | [P1_SPECS](hardware/P1_SPECS.md) | 2026-12-29 | — |
| HW-04 | AO/UO: MCP4822 + LM358B + AD5412 + оптореле | DECIDED | [P1_SPECS](hardware/P1_SPECS.md) | 2026-12-29 | `P1_BOM`, `P2_BOM` (рев. 2–5) |
| ARCH-10 | ~~Статический `IB_OUT_EN`~~ Заменено `ARCH-12` | ЗАМЕНЕНО | [ADR-008](architecture/ADR-008.md) | 2026-12-29 | — |
| ARCH-11 | Без 12 В/АЦП все 10 входов P1 недостоверны | DECIDED | [ADR-012](architecture/ADR-012.md) | 2026-12-30 | — |
| ARCH-12 | Импульсное разрешение P2 (Y7, 0,6–1,5 с) | DECIDED | [ADR-013](architecture/ADR-013.md) | 2026-12-30 | — |
| ARCH-13 | Классы клемм и стойкость 1 кВ / 42 Ом | DECIDED | [NFUNC-005](requirements/NFUNC-005.md) | 2026-12-30 | — |
| PWR-05 | Ввод: 20,0–30,0 В, OVP 31–35 В, возврат ≤ 29,2 В, `24V_OK` | DECIDED | [ADR-006](architecture/ADR-006.md) | 2026-12-30 | `P1_BOM`, `P2_BOM` (рев. 5: `B2-01` + `B2-16` `TPS3808G01DBVR`) |
| FW-01 | ESP-IDF (`idf.py`) | DECIDED | [ADR-009](architecture/ADR-009.md) | 2026-12-29 | — |
| DEC-040 | АКБ 21,0–29,2 В | DECIDED | [ADR-006](architecture/ADR-006.md) | 2026-12-29 | — |
| DEC-041 | DNP AO/UO и AI на P1 «Огород» | DECIDED | [Матрица](hardware/PORTS_MATRIX.md) | 2026-12-29 | `P1_BOM` (рев. 2–5) |
| DEC-042 | Аварийный режим АКБ ≥ 8 ч | DECIDED | [ADR-010](architecture/ADR-010.md) | 2026-12-29 | — |
| DEC-043 | Последнее слово за пользователем | DECIDED | [NFUNC-004](requirements/NFUNC-004.md) | 2026-12-29 | — |
| DEC-044 | SMS/Telegram + контроль молчания 1 ч / 15 мин | DECIDED | [ADR-011](architecture/ADR-011.md) | 2026-12-29 | `P1_BOM` (рев. 2–5) |
| LOGIC-01 | Логика полива | DECIDED | [FUNC-005](requirements/FUNC-005.md) | 2026-12-29 | — |
| PWR-04 | Вход `MAINS_OK` | DECIDED | [ADR-010](architecture/ADR-010.md) | 2026-12-29 | — |

## Уточнения владельца от 30.12.2026 (`1-А / 2-А / 3-А / 4-А` и температура)

| Пункт | Решение владельца | Где зафиксировано |
|---|---|---|
| `1-А` Датчик давления (`BOM-03`) | `RS-485 Modbus RTU` (`DA110-10-RS` / `06-RS`, альт. `ОВЕН ПД100И-1х3-R`) или без него | `ADR-005`, `P1_BOM` (рев. 2–5) |
| `2-А` Сотовый модуль (`CELL-01`) | `Waveshare A7670E Cat-1 HAT` (`UART 3,3 В`) + `DC-DC 24→5 В ≥ 3 А` | `ADR-011`, `P1_SPECS`, `P1_BOM` (рев. 2–5) |
| `3-А` Выносные антенны | Wi-Fi в базе (`SMA-M` + `U.FL→SMA-F`), 4G опционально | `NFUNC-001`, `P1_BOM` (рев. 2–5) |
| `4-А` Порядок поиска | `P1_SPECS`/`P1_CALC`/`DATASHEETS` → РФ-склад `BOM-02`/`BOM-03`/`CELL-01` (выполнено) | `P1_BOM`, `P2_BOM` (рев. 2–5) |
| Температура внутри шкафа | **`0…+70 °C`** (убрать `−40…+85` / `−10…+70`); датчики снаружи — макс. **+50 °C** | `P1_BOM`, `P2_BOM` (рев. 4–5); ждёт правки `DECISION_BASE`, `P1_SPECS`, `P2_SPECS`, `ADR-002`, `NFUNC-001` |

<a id="bom-01"></a>

## BOM-01 · Задание на подбор компонентов AO/UO

**Статус OPEN (последний пересчёт цены — `рев. 2` от 30.12.2026; актуальные файлы `P1_BOM.md` и `P2_BOM.md` — `рев. 5`).** На 30.12.2026 цена `AD5412AREZ-REEL7` — `1 130 ₽` (от 3 шт.) → узел AO/UO `1 507,80 ₽`/плату (`3 015,60 ₽` на P1+P2 без `TLP172AM`, `KIT-P`, доставки). Открыты обвязка `KIT-P`, буферы `A-02`, освежение цен `MCP4822`/`LM358B`, доставка.

<a id="tasks"></a>

## Задания ролям (статус на 30.12.2026)

| Роль | Задача сейчас | Результат | Чего ждёт |
|---|---|---|---|
| Владелец | Образцы YF-S401, 2W51-20, CWT, поплавки; залить ветку `bom/p1-temp-0-70` (рев. 5) и при необходимости прислать `P1_SPECS`, `P2_SPECS`, `DECISION_BASE` | F-01…F-04, PR | — |
| system-architect | Обновить `DECISION_BASE.md`, `ADR-002.md`, `NFUNC-001.md` на **`0…+70 °C`**; далее A-30, A-32, A-33, A-39 в `FUNC-005`, затем A-09, A-11, A-13 | Правки требований | — |
| bom-selector | **30.12.2026, рев. 5:** веб-поиском закрыты `B2-10` (`HR911105A` `190 ₽`, 381 шт.), `B2-12` (`DS3231SN#T&R` `1 020 ₽` vs `DS3231S` `3 380–3 470 ₽`), `B2-16` (`TI TPS3808G01DBVR` `110 ₽`, 1 041 шт., 2–3 дня). **Осталось:** MOQ строки `190 ₽` `HR911105A`, цена `TPS4H000`/TI `TCA9539PWR`, розница `SMAJ33CA`/`W5500`, `TPS26611DDFR`, освежение `MCP4822`/`LM358B`, пассив/логика `0…+70 °C`, DC-DC `24→5 В ≥3 А`, пигтейл `U.FL→SMA-F`, карта регистров `DA110` | [P1_BOM](BOM/P1_BOM.md), [P2_BOM](BOM/P2_BOM.md), рев. 5 | Дозапросы поставщикам, `FUNC-005.md` |
| circuit-engineer | Строки 1–6 и 8 [`#gate-check`](#gate-check); замена `−40…+85`/`−10…+70` → **`0…+70 °C`** в `P1_SPECS`/`P2_SPECS`; сверка полного PDF `SBVS050N` (`TPS3808G01`: гистерезис, `I_SENSE`, `SENSE max`, пины 3/4, формула `C_T` под `≥ 100 мс`) и референс-схемы `W5500` ↔ `HR911105A`; расхождения по `Y7`, `P12`/`P14`, «Только USB» и `24V_OK` на P2 | [HW-05](#hw05) | — |
| engineering-auditor | Узкая повторная проверка строк 1–8 `#gate-check` (с учётом рев. 5 BOM и `0…+70 °C`) | [AUDIT-002](AUDIT/AUDIT-002.md) | Правки `circuit-engineer` и оставшихся пунктов |
| firmware | `FW-02`: B-01…B-06, `XCELL`/`A7670E` | `firmware/` | — |

<a id="hw05"></a>

## HW-05 · Сверка до схемы от 30.12.2026

**OPEN.** Сохранены выводы сверки от 30.12.2026 (`main · 1445630`): 41 контакт модуля, 32 GPIO, 7 адресов I²C, стык 26/26, `DS3231` выв. 5…12 на GND, `TLP172AM` `SO6 11-4M1S` (`1/3/4/6`), `TPS4H000` ±20 %, `TPS26600` Eq. 4, 8 ответов владельца и ответы `AUDIT-002` (30.12.2026). Актуальная замена `B2-10` при `0…+70 °C`: основной — **`HR911105A`** (`190 ₽`), резерв — `Bel 08B0-1X1T-36-F`, исключён — `PH9085.011NLT`. Актуальный `B2-16`: **`TI TPS3808G01DBVR`** (`110 ₽`).

<a id="gate-check"></a>

## Проверка восьми правок до схемы P1 · 30.12.2026

| № | Предписание аудита | Внёс архитектор | Осталось |
|---:|---|---|---|
| 1 | 10 входов недостоверны без 12 В/АЦП; развязка `+12V_SENS` | `ADR-012`, `FUNC-005` | circuit-engineer: схема 12 В, делитель/фильтр CH5 |
| 2 | `TLV803` не подходит на 24 В; кандидат `TPS3808G01`; `/CLR` `SN74LVC1G123` | `FUNC-003`, `ADR-006` | circuit-engineer: сверка `SBVS050N` (гистерезис, `I_SENSE`, `SENSE max`, пины 3/4, `C_T` / 300 мс), цепь возврата. **BOM закрыт в рев. 5:** `TI TPS3808G01DBVR` (`9000474638`, `110 ₽`, 1 041 шт., 2–3 дня) |
| 3 | 1 кВ / 42 Ом; RS-485 2 ступень; 1-Wire (предел 6 В) | `NFUNC-005` | circuit-engineer: расчёт уличных клемм |
| 4 | Делитель `OVP` (31–35 В / возврат ≤ 29,2 В), `MODE` на `RTN` | `ADR-006` | circuit-engineer: `P1_SPECS`, `P2_SPECS` (`20,0–30,0 В`) |
| 5 | 3,3 В: 912 мА / 1,5 А; USB 573 мА → `W5500` в сбросе | — | circuit-engineer |
| 6 | Подтяжки 4,7 кОм к GND на `P12`, `P14`, `P15` | `ADR-011` | circuit-engineer |
| 7 | **Закрыто по поиску в рев. 5 (30.12.2026):** `PH9085` убран из `B2-10` (в исключениях); `SOP-4` → `SO6 (11-4M1S, 1/3/4/6)` в `B2-03` обоих BOM; `HR911105A` (`0…+70 °C`, `8003236742`, `190 ₽`, 381 шт.) — вар. A `B2-10`; `DS3231SN#T&R` (`1 020 ₽`) оставлен вместо `DS3231S` (`3 380–3 470 ₽`); `TPS3808G01DBVR` (`9000474638`, `110 ₽`, 1 041 шт.) добавлен в `B2-16` | — | circuit-engineer: сверка `W5500` ↔ `HR911105A` и PDF `SBVS050N`; bom-selector: уточнить MOQ строки `190 ₽` на `chipdip.ru`; затем engineering-auditor |
| 8 | Импульсы разрешения P2 с `Y7`, 3-конт. перемычка | `ADR-013`, `INTERBOARD` | circuit-engineer: цепь |

## Статус модулей

| Модуль | Стадия | Последний коммит | Ответственный | Примечание |
|---|---|---|---|---|
| P1 (SGR.CPU) | `P1_BOM.md` **рев. 5** (30.12.2026): закрыты `B2-10`, `B2-12`, `B2-16` (`0…+70 °C`); `P1_SPECS.md` ждёт патча | — | circuit-engineer | 9 DI, 2 NTC, 8 DO, 2 AO+1 UO (DNP «Огород»), W5500, 2 RS-485 |
| P2 (SGR.OPT) | `P2_BOM.md` **рев. 5** (30.12.2026); `P2_SPECS.md` ждёт патча | — | circuit-engineer | Без МК. 7 DI, 4 NTC, 2 AI, 8 DO, 2 AO+1 UO |
| SGR.PWR | Логика утверждена; добавить `DC-DC 24→5 В ≥ 3 А` под `A7670E` | — | circuit-engineer | `PWR-03` |
| SGR.DRIVE | Отложено | — | bom-selector | Ждёт `DRIVE-01` |
| Firmware | ESP-IDF (`ADR-009`), стенд `FW-02` | — | firmware | `FUNC-005` |