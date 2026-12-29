# Паспорта и листовки · P1, P2, АКБ

**29.12.2026.** Ссылки на документы, использованные в [P1_SPECS](P1_SPECS.md), [P2_SPECS](P2_SPECS.md), [P1_CALC](P1_CALC.md) и [PWR_CALC](PWR_CALC.md). Сами PDF в репозитории не хранятся: это документы производителей.

## Открывал и брал из них значения

| Компонент | Ссылка | Что взято | Что проверить |
|---|---|---|---|
| AD5412 | [Паспорт Analog Devices](https://wcm-cce.cldnet.analog.com/media/en/technical-documentation/data-sheets/ad5412_5422.pdf) | `CLEAR`, `LATCH`, `SCLK`, питание, нагрев | — |
| TPS4H000-Q1 | [Паспорт TI](https://www.ti.com/lit/gpn/tps4h000-q1) | Предел тока, пороги, `THER`, выводы | `K_CL`, `V_CL(th)` по PDF |
| TPS2660 | [Паспорт TI](https://ti.com/lit/gpn/TPS2660) · [страница](https://www.ti.com/product/tps2660) | Диапазон 4,2–60 В, переполюсовка, предел 0,1–2,23 А | Формулу `I_LIM` по PDF |
| TCA9539 | [Паспорт TI](https://ti.com/lit/gpn/tca9539) | `RESET`, адреса, диапазон температур | — |
| TLP172AM | [Страница Toshiba](https://toshiba.semicon-storage.com/tw/semiconductor/product/optoelectronics/photorelay-mosfet-output/detail.TLP172AM.html) · [копия паспорта у дистрибьютора](https://xonstorage.blob.core.windows.net/pdf/toshiba_tlp172amtple_apr22_xonlink.pdf) | 60 В, 0,5 А, `R_ON`, время переключения | **Ток утечки** |
| IPS8160HQ (вариант B) | [Листовка ST, копия](https://datasheet.sic-components.com/ips8160hq.pdf) · [ссылка ST из матрицы портов](https://www.st.com/resource/en/datasheet/ips8160hq.pdf) | Питание, сопротивление, минимальный предел тока | Максимальный предел тока |
| W5500 | [Страница WIZnet](https://wiznet.io/products/ethernet-chips/w5500) | Потребление и режим сна | — |
| LiFePO4 (пример) | [Victron Lithium SuperPack](https://www.victronenergy.com/upload/documents/Datasheet-12%2C8V-&-25%2C6-Lithium-SuperPack-EN.pdf) | Заряд 0…+45 °C, разряд −20…+50 °C | Паспорт купленной батареи |
| AGM 12 В 18 А·ч (примеры) | [Zeus PC18-12](https://zoro.com/static/cms/enhanced_pdf/Power%20Cell%20LLC%20dba%20Zeus%20Battery%20Products_ZEUSxxSLAxxSPECxxSHEETxxPC18xx12xx7a5163.pdf) · [NPP NP12-18](https://www.lemona.lt/Files/Instrukcijos/TI/En/Pdf/NP12V-18Ah.pdf) | Диапазоны температур, подзаряд | Паспорт купленной батареи |

## Не открывал

Эти компоненты названы в спецификациях, но их паспорта я не проверял. Номиналы и распиновку сверить до схемы.

| Компонент |
|---|
| ESP32-S3-WROOM-1U-N16R2 |
| MCP3208, MCP4822, LM358B, опора REF3030 |
| TCA9555, DS2482-100, DS3231, батарея BR2032 |
| 74LVC540, 74LVC125, 74LVC244, 74LVC14, 74HC138, 74LVC1G11 |
| TVS SMAJ33CA, мультивибратор, супервизор |
