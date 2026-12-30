# Паспорта и листовки · P1, P2, АКБ

**29.12.2026 (обновлено 30.12.2026 по итогам `BOM-02`, `BOM-03`, `CELL-01`).** Ссылки на документы, использованные в [P1_SPECS](P1_SPECS.md), [P2_SPECS](P2_SPECS.md), [P1_CALC](P1_CALC.md) и [PWR_CALC](PWR_CALC.md). Сами PDF в репозитории не хранятся: это документы производителей.

## Открывал и брал из них значения

| Компонент | Ссылка | Что взято | Что проверить |
|---|---|---|---|
| AD5412 | [Паспорт Analog Devices](https://wcm-cce.cldnet.analog.com/media/en/technical-documentation/data-sheets/ad5412_5422.pdf) | `CLEAR`, `LATCH`, `SCLK`, питание, нагрев | — |
| TPS4H000-Q1 (`TPS4H000AQPWPRQ1`) | [Паспорт TI (`SLVSD73B`)](https://www.ti.com/lit/gpn/tps4h000-q1) | `V_CL(th)=0,8 В`, `K_CL=300` подтверждены (30.12.2026); `R_ON max` 2 Ом, −40…+125 °C; **точность `I_LIM` = ±20 %** (до 0,24 А/кан.), а ±15 % — это Current Sense > 5 мА | Запрос цены РФ, испытание на макете |
| TPS2660 (`TPS26600PWPR`) | [Паспорт TI (`SLVSDG2G`)](https://ti.com/lit/gpn/TPS2660) · [страница](https://www.ti.com/product/tps2660) | 4,2–60 В, 150 мОм, реверс −60 В, предел 0,1–2,23 А, рег. OVP; **`TPS26602` исключить** (38 В clamp) | **Опечатка знака в Eq. 4** (`I_CB` ниже `I_CL` на 30 мА, TI E2E) — проверить по PDF и макету |
| TCA9539 (`TCA9539PWR`) | [Паспорт TI (`SCPS202C`)](https://ti.com/lit/gpn/tca9539) | 1,65–5,5 В, 400 кГц, `/RESET`, адреса, все порты входы при старте | **Не путать с UMW** при закупке! |
| TLP172AM (`TLP172AM(TPL,E)`) | [Страница Toshiba](https://toshiba.semicon-storage.com/tw/semiconductor/product/optoelectronics/photorelay-mosfet-output/detail.TLP172AM.html) · [копия паспорта](https://xonstorage.blob.core.windows.net/pdf/toshiba_tlp172amtple_apr22_xonlink.pdf) | 60 В, 0,5 А, `R_ON ≤ 2 Ом`, `I_FT ≤ 3 мА`, −40…+110 °C; **30.12.2026: `I_OFF max = 1 мкА`** (Farnell / Toshiba) | Утечку при **+70 °C** проверить на образце по реальному PDF Toshiba |
| TCA4307 (`TCA4307DGKR`) | Паспорт TI `SCPS270B` (проверено 30.12.2026) | 2,3–5,5 В, −40…+125 °C, Z-сост. без питания, stuck-bus recovery (~40 мс, до 16 имп. SCL) | — |
| TCA9555 (`TCA9555PWR`) | Карточка TI / `chipdip.ru` (30.12.2026) | 16-бит I/O без `/RESET` | Сверить точное имя суффикса по PDF TI |
| CA-IS3092W | Паспорт Chipanalog (30.12.2026) | 3–5,5 В, встр. DC-DC (`V_ISO ≤ V_CC`), 0,5 Мбит/с, 5 кВrms, −40…+125 °C, ±20 кВ ESD, 1/8 UL | Размах A/B при `V_ISO = 3,3 В` на длинной линии |
| ESP32-S3-WROOM-1U-N16R2 | Паспорт Espressif (30.12.2026) | 16 МБ Flash, 2 МБ Quad PSRAM, `IO35–37` свободны, −40…+85 °C; `N16R8` запрещён | Сверить распиновку до схемы |
| DS3231 (`DS3231SN#T&R`) | Сравнение `SN`/`M`/`S` (30.12.2026) | −40…+85 °C, кварц + TCXO, ±2 ppm (`S`: 0…+70 °C, `M`: MEMS ±5 ppm) | Сверить PDF до схемы |
| BR2032 | Паспорт Panasonic (30.12.2026) | 3 В, 200 мА·ч, −40…+85 °C; макс. **720 ч суммарно при +80…+85 °C** | Ресурс при рабочей температуре шкафа |
| Waveshare A7670E Cat-1 HAT | Waveshare Wiki + A7670 HW Design V1.00/V1.03 (30.12.2026) | LTE-FDD B1/B3/B5/B7/B8/B20 + GSM 900/1800, SMS, джампер UART 3,3 В, пики TX до 2,0 А (запас 2,8 А), в sleep UART недоступен без `DTR` | Живой SMS-тест на местной SIM |
| DA110-10-RS / DA110-06-RS | Карточка характеристик (30.12.2026) | RS-485 Modbus RTU, 12–30 В DC, ≤ 1 % ВПИ, IP65, нерж., G1/2", −20…+125 °C, перегрузка 150 % | **Запросить карту регистров Modbus** |
| HR911105A *(исключён)* | Страница производителя / Flux (30.12.2026) | **Только 0…+70 °C** (−40…+85 °C — хранение!) | Заменить на `Bel 08B0-1X1T-36-F` / `Pulse PH9085.011NLT` + RJ45 |
| IPS8160HQ (вариант B) | [Листовка ST, копия](https://datasheet.sic-components.com/ips8160hq.pdf) · [ссылка ST из матрицы портов](https://www.st.com/resource/en/datasheet/ips8160hq.pdf) | Питание, сопротивление, минимальный предел тока | Максимальный предел тока |
| W5500 | [Страница WIZnet](https://wiznet.io/products/ethernet-chips/w5500) | Потребление и режим сна | **Температурный диапазон и распиновка по PDF** |
| LiFePO4 (пример) | [Victron Lithium SuperPack](https://www.victronenergy.com/upload/documents/Datasheet-12%2C8V-&-25%2C6-Lithium-SuperPack-EN.pdf) | Заряд 0…+45 °C, разряд −20…+50 °C | Паспорт купленной батареи |
| AGM 12 В 18 А·ч (примеры) | [Zeus PC18-12](https://zoro.com/static/cms/enhanced_pdf/Power%20Cell%20LLC%20dba%20Zeus%20Battery%20Products_ZEUSxxSLAxxSPECxxSHEETxxPC18xx12xx7a5163.pdf) · [NPP NP12-18](https://www.lemona.lt/Files/Instrukcijos/TI/En/Pdf/NP12V-18Ah.pdf) | Диапазоны температур, подзаряд | Паспорт купленной батареи |

## Не открывал / требует проверки полного PDF

Эти компоненты названы в спецификациях, но их полные паспорта не проверялись. Номиналы и распиновку сверить до схемы.

| Компонент | Примечание на 30.12.2026 |
|---|---|
| `W5500` (полный PDF) | Температурный диапазон в сниппете не раскрыт |
| `MCP3208`, `MCP4822`, `LM358B`, опора `REF3030` | Не проверялись в `BOM-02` |
| `DS2482S-100+` | Сверить суффикс и температуру по PDF |
| `74LVC540`, `74LVC125`, `74LVC244`, `74LVC14`, `74HC138`, `74LVC1G11` | Не проверялись |
| `SMAJ33CA` (UMW), мультивибратор, супервизор | Для UMW `SMAJ33CA` запросить PDF и проверить `V_C` < 62 В при Ipp |
| `Bel 08B0-1X1T-36-F` / `Pulse PH9085.011NLT` | Сверить посадку и температуру −40…+85 °C |
