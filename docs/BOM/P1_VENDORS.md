# P1_VENDORS · Сравнение поставщиков РФ (критические позиции P1)

**Дата среза:** 31.12.2026 · **Рынок:** Россия, валюта: **RUB (`₽`)**.
Файл сопровождает [P1\_BOM.md рев. 7](https://www.google.com/search?q=P1_BOM.md) и [P2\_BOM.md рев. 6](https://www.google.com/search?q=P2_BOM.md). **Не разрешает закупку** — служит матрицей выбора артикулов и поставщиков и контроля рисков подмен/клонов. С учётом `DEC-051` срок, остаток и MOQ не являются ограничением; критично наличие точного артикула в продаже в РФ.

## 1. Сводное сравнение по критическим позициям

| Позиция (MPN) | Основной поставщик (РФ) | Цена / примечание | Альтернативный поставщик / замена | Цена / примечание | Риски и примечания |
|---|---|---|---|---|---|
| **`Finder 40.52.9.021.0000`** (реле, 21 В DC, без АКБ) | [`etm.ru` `3930435`](https://www.etm.ru/cat/nn/3930435) | **623,14 ₽** (31.12.2026) | SSR `Finder 34.81.7.024.9024` (`etm.ru` `7826312`) | **1 575,61 ₽** (`chipdip` `9000620474` — 2 000 ₽) | Проверить по графику Finder допустимость длительных 24 В при +70 °C; для профиля с АКБ — только SSR |
| **Уличный t° RS-485** (`DEC-050`) | `ComWinTop CWT-TH02S` / `XY-MD02` (маркетплейсы РФ) | `OPEN` | `Thermokon AGS55+ Basic` (`sensormatica.ru`) / `ОВЕН ПВТ110` | `OPEN` / 19 324,80 ₽ | У `CWT-TH02S` IP44 → нужен экран/бокс IP65; до оплаты получить карту регистров и проверить `COM` |
| **`TCA9539PWR`** (TI, 1 шт./P1) | [`chipdip.ru` `8061805350`](https://www.chipdip.ru/product/pca9539pw-118-iic-smbus-16-bitnyy-port-vvoda-vyvoda-nxp-8061805350) (**`PCA9539PW,118`**, NXP) | `OPEN` (разрешённая замена) | `promelec.ru` `243492` (TI) / `chipdip.ru` `8017562900` | Нет в наличии (спр. 143,98 ₽, ECCN) | **Исключить** `chipdip.ru` `8068603377` (UMW) и любые **`PCA9539R…`**! |
| **`SN74HC138PWR`** (1 шт./P1) | [`chipdip.ru` `8000253029`](https://www.chipdip.ru/product/sn74lvc138apwr-id7-3-na-8-dekoder-texas-instruments-8000253029) (**`SN74LVC138APWR`**, TI) | `OPEN` (от 55 шт. 47 ₽, MOQ 16) | `chipdip.ru` `8052540281` (`SN74HC138PWR`) | MOQ 270 шт. | `SN74LVC138APWR` — разрешённая замена (`P1_SPECS.md#subst`) |
| **`AP63203WU-7`** (buck USB, 1 шт./P1) | [`chipdip.ru` `8025974122`](https://www.chipdip.ru/product/ap63203wu-7-diodes-8025974122) | **150 ₽** (31.12.2026, `2 066 шт.`, Москва) | — | — | Заменил `TPS54302DDCR` (вход от 3,8 В) |
| **`SMAJ5.0CA`** (UMW, 4 шт./P1) | [`chipdip.ru` `9001169247`](https://www.chipdip.ru/product/smaj5.0ca-zaschitnyy-diod-dvunapravlennyy-400vt-5v-sma-umw-9001169247) | `OPEN` (31.12.2026) | Любой `SMAJ5.0CA` (пробой ≤ 7,1 В, ≤ 9,2 В @ 43,5 А) | `OPEN` | Заменил `SMAJ6.0CA` |
| **`BAV21W-7-F`** (10 шт./P1) | [`chipdip.ru` `8017537674`](https://www.chipdip.ru/product/bav21w-7-f-diod-impulsnyy-smd-250v-100ma-50ns-diodes-8017537674) | `OPEN` (кратн. 5 шт.) | `chipdip.ru` `8021842220` | `OPEN` | Диоды смачивания входов (`≥ 200 В`) |
| **`SS310` / `SS56`** | [`chipdip.ru` `9001624684`](https://www.chipdip.ru/product/ss310-diod-shottki-3a-100v-smc-do-214ab-yj-9001624684) (`SS310`) | `OPEN` | [`chipdip.ru` `8015846553`](https://www.chipdip.ru/product/ss56-50ua-60v-60v-700mv-5a-5a-smb-schottky-barrier-born-8015846553) (`SS56`) | `OPEN` | Сверить `V_F` по кривой (`≤ 0,40 В @ 1 А` для GND→шина) |
| **`SN74LVC1G14DBVR`** (×2) / **`1G08DBVR`** (×2) | [`chipdip.ru` `9000018331`](https://www.chipdip.ru/product/sn74lvc1g14dbvr-odnokanalnyy-invertor-s-texas-instruments-9000018331) / [`9000043235`](https://www.chipdip.ru/product/sn74lvc1g08dbvr-odinochnyy-element-i-s-texas-instruments-9000043235) | `OPEN` (31.12.2026) | `chipdip.ru` `8064283325` (`1G08`) | `OPEN` | Доп. замена: Nexperia с `Ioff` |
| **Кварц 25 МГц SMD 3225** (`W5500`) | [`chipdip.ru` `8064705590`](https://www.chipdip.ru/product/qc3225.0000f12b12m-qantek-8064705590) (`QANTEK`) | `OPEN` | `8015913576` (`Liming`) / `8069785208` (`ECS`) | `OPEN` | Сверить нагрузочную ёмкость с конденсаторами `W5500` |
| **`TPS4H000AQPWPRQ1`** (2 шт./P1) | [chipdip.ru 8068810958](https://www.google.com/search?q=https%3A%2F%2Fwww.chipdip.ru%2Fproduct%2Ftps4h000aqpwprq1-ti-8068810958) | **370 ₽**, MOQ 26, 5 нед. | `efind.ru` («Синьхан Микро») | Цена не раскрыта | **Замена запрещена** |
| **`TBU-CA065-200-WH`** (4 шт./P1) | [chipdip.ru 9000218288](https://www.google.com/search?q=https%3A%2F%2Fwww.chipdip.ru%2Fproduct%2Ftbu-ca065-200-wh-podaviteli-vybrosov-napryazheniya-bourns-9000218288) | **180 ₽**, `1 797 шт.`, Москва | [tmelectronics.ru](https://www.google.com/search?q=https%3A%2F%2Fwww.tmelectronics.ru%2Fproduct%2FTBU-CA065-200-WH%2F) / `promelec.ru` `317158` | От 220 ₽ / по запросу | **Замена запрещена** |
| **`TPS54360DDAR`** (buck 3,456 В / 12 В) | [chipdip.ru 9000178619](https://www.google.com/search?q=https%3A%2F%2Fwww.chipdip.ru%2Fproduct%2Ftps54360ddar-dc-dc-preobrazovatel-adj-texas-instruments-9000178619) | **160 ₽**, `3 986 шт.` | `TPS54260DGQR` (`chipdip.ru` `9000112225`) | 270 ₽ | — |
| **`W5500`** (LQFP-48, 1 шт./P1) | `promelec.ru` `362071` | 228,26 ₽ *(от)* | [chipdip.ru 9000359316](https://www.google.com/search?q=https%3A%2F%2Fwww.chipdip.ru%2Fproduct%2Fw5500-is-ethernet-kontrollera-tcp-ip-lqfp-48-wiznet-9000359316) | **1 011 ₽** (4–5 дн.) | Уточнить розницу 1 шт. на `promelec.ru` |
| **`HR911105A`** (HanRun, 1 шт./P1) | [chipdip.ru 8003236742](https://www.google.com/search?q=https%3A%2F%2Fwww.chipdip.ru%2Fproduct%2Fhr911105a-gn-rj45-gnezdo-na-platu-0.85-inch-tx-hanrun-8003236742) | **190 ₽**, `381 шт.` | `chipdip.ru` (резерв) | 204,77 ₽ | Сверить по чертежу HanRun A/6 |
| **`TPS3808G01DBVR`** (2 шт./P1 «Огород») | [chipdip.ru 9000474638](https://www.google.com/search?q=https%3A%2F%2Fwww.chipdip.ru%2Fproduct%2Ftps3808g01dbvr-supervizor-adj-sot-23-6-texas-instruments-9000474638) | **110 ₽**, `1 041 шт.` | `chipdip.ru` (резерв) | 130 ₽ | **Не путать с клоном `XBLW`!** |
| **Пигтейл `U.FL→SMA-F`** | [radio5g.ru art. 2164](https://www.google.com/search?q=https%3A%2F%2Fradio5g.ru%2Fshop%2Fsetevoe-oborudovanie-dlya-interneta%2Fpigtejly%2Fu-fl-sma-female) | **250 ₽** (130 мм) | `kroks.ru` / `gsm-repiteri.ru` | 350 ₽ / 90 ₽ | Не RP-SMA |
| **`MCP4822-E/SN`** (DNP P1 / P2) | [chipdip.ru 9000352226](https://www.google.com/search?q=https%3A%2F%2Fwww.chipdip.ru%2Fproduct%2Fmcp4822-e-sn-12-bit-resistor-string-microchip-9000352226) | 300 ₽ (от 3 шт. **240 ₽**) | [platan.ru 2017302195](https://www.google.com/search?q=https%3A%2F%2Fwww.platan.ru%2Fcgi-bin%2Fqwery.pl%2Fid%3D2017302195) | 252 ₽ | — |

## 2. Реестр рисков подмен и исключённых позиций

| Позиция | Что встречается у поставщиков | Почему исключить |
|---|---|---|
| `TCA9539PWR` | `chipdip.ru` `8068603377` (UMW), `PCA9539R…` | Клон UMW; у `PCA9539R` сброс не стирает регистры |
| `TPS3808G01DBVR` | `XBLW TPS3808` | Клон; требуется оригинал TI |
| `LM358BIDR` | `chipdip.ru` `8066068942` (`LM358BIDR-TUDI`) | Сторонний бренд; нужен TI |
| `SMCJ30A` | Серия `SMCJ-HR` | Не соответствует расчёту |
| `TLV803EA30DBZR` | Модификации с `R` / `V` перед `DBZ` | Другая распиновка корпуса |
| `CA-IS3092W` | `CA-IS3092VW` | Другое назначение выводов 7 и 14 |
| `TPS26600PWPR` | `TPS26602` | Не отключает перенапряжение |
| Пигтейл Wi-Fi | `Microchip RN-UFL-SMA6` | Разъём `RP-SMA` вместо `SMA-F` |
| `HR911105A` | `PH9085.011NLT` | Силовой трансформатор, не Ethernet |

## 3. Что запросить письменно до оплаты

1. **`Finder 40.52.9.021.0000`:** график допустимого напряжения катушки при **+70 °C** (подтверждение длительных 24 В).
2. **Уличный датчик температуры RS-485:** карта регистров Modbus, скорость по умолчанию (`9600 8N1`), схема земли (`COM` vs минус питания).
3. **`chipdip.ru` / `promelec.ru`:** розничные цены на `OPEN`-позиции из `P1_BOM.md` рев. 7 и наличие `SN74LVC2G126DCUR` в РФ.
4. **Краны `2W51-20` / `2W51-25`:** письменное подтверждение пары «клапан + катушка `ES DC24`».
