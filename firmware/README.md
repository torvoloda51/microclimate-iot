# Прошивка P1

Сейчас здесь два результата: **логика полива** с тестами на компьютере и **прошивка стенда** B-01…B-04. Управления настоящими кранами нет: связь логики с платой P1 пишется после допуска схемы.

| Папка | Что внутри |
|---|---|
| `components/irrigation` | логика полива по [FUNC-005](../docs/requirements/FUNC-005.md), без обращений к железу |
| `components/di_valid` | достоверность входов и зачёт импульсов по [ADR-012](../docs/architecture/ADR-012.md) |
| `components/state_store` | запись состояния по [ADR-014](../docs/architecture/ADR-014.md): отдельный раздел NVS, запись с обратным чтением |
| `components/bench` | стенд: счёт импульсов, генератор, `WDI`, имитация обновления, Wi-Fi, веб, W5500 |
| `tests` | тесты на компьютере и модель огорода |

## Тесты на компьютере

Нужны `cmake` и `gcc`. ESP-IDF не нужен.

```bash
cmake -S firmware/tests -B build-tests
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
build-tests/test_fuzz 200        # длинный прогон, около 3 минут
```

## Стенд

Нужен ESP-IDF 6.1.1 ([ADR-009](../docs/architecture/ADR-009.md)).

```bash
cd firmware
idf.py set-target esp32s3
idf.py build flash monitor                      # проверяемая плата
idf.py -B build-gen -D SDKCONFIG=build-gen/sdkconfig menuconfig   # роль «Генератор импульсов»
idf.py -B build-gen -D SDKCONFIG=build-gen/sdkconfig build flash  # вторая плата
```

Настройки — `menuconfig`, раздел «SGR: стенд B-01...B-04». Порядок испытаний и бланки результатов:

| Проверка | Протокол |
|---|---|
| B-01 | [PROTO-001](../docs/tests/PROTO-001.md) |
| B-02, B-02+ | [PROTO-002](../docs/tests/PROTO-002.md) |
| B-03, B-03+ | [PROTO-003](../docs/tests/PROTO-003.md) |
| B-04 | [PROTO-004](../docs/tests/PROTO-004.md) |
| B-05 | [PROTO-005](../docs/tests/PROTO-005.md) |

Пароль точки доступа `SGR-BENCH` создаётся на плате при первом запуске и печатается в журнал. В репозиторий его не записывать.
