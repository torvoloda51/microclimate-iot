// Достоверность дискретных входов и зачёт импульсов. Без обращений к железу.
// Основание: docs/architecture/ADR-012.md, docs/hardware/P1_CALC.md («Шина смачивания…», «Контроль смачивания…»),
// docs/hardware/P1_SPECS.md («Достоверность DI»).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Коды MCP3208. Таблица «Границы для прошивки с учётом допусков», P1_CALC.
#define DIV_CH5_MIN 2780      // норма 12 В, нижняя граница
#define DIV_CH5_MAX 3729      // норма 12 В, верхняя граница
#define DIV_CH5_RETURN 3001   // возврат в норму
#define DIV_CH4_MAX 2276      // выше: выборка негодна
#define DIV_GAP_MAX_MS 100    // между соседними проверками, ADR-012 п. 2
#define DIV_PAIR_MIN_US 4000  // вторая проверка не раньше 4 мс после чтения входов
#define DIV_RETURN_MS 10000   // возврат в норму: 10 с подряд
#define DIV_DISCARD_MS 500    // импульсы после недостоверности ещё 0,5 с не засчитывать
#define DIV_MAX_COUNTERS 8

// Одна пара CH4, CH5.
typedef struct {
    bool bus_ok;    // АЦП ответил, нулевой бит обоих кадров равен 0
    uint16_t ch4;
    uint16_t ch5;
} div_sample_t;

typedef struct {
    bool inputs_valid;          // итог для всех 10 входов
    bool have_prev;
    bool prev_ok;               // предыдущая проверка была годной
    bool returning;
    uint32_t prev_ms, return_ms, valid_ms;
    uint8_t n;
    uint32_t prev_raw[DIV_MAX_COUNTERS];
    uint32_t credited[DIV_MAX_COUNTERS];
    uint32_t discarded[DIV_MAX_COUNTERS];
    uint32_t gaps;              // пауз длиннее 100 мс
    uint32_t bad_samples;
} div_t_;

// Разбор 24-битного ответа MCP3208. false — нулевой бит прочитан как 1 (нет связи).
bool div_mcp3208_decode(const uint8_t rx[3], uint16_t *code);

// Годность одной пары. Не учитывает выдержку возврата.
bool div_sample_ok(const div_sample_t *s);

// inputs_valid становится true только после 10 с кода CH5 не ниже 3001.
void div_init(div_t_ *d, uint8_t counters);

// Вызывать при каждой проверке 12 В. raw — сырые счётчики в тот же момент.
// Импульсы за промежуток засчитываются один раз и только если обе его границы годны,
// а длина не больше 100 мс. Возвращает inputs_valid.
bool div_check(div_t_ *d, uint32_t now_ms, const div_sample_t *s, const uint32_t *raw);

// Подавление дребезга по фронтам (вход ветра, B-02: дребезг 1–5 мс).
// Уровень признаётся, если держался не меньше hold_us. Импульс = подтверждённый переход 0 → 1.
typedef struct {
    uint32_t hold_us;
    uint32_t last_edge_us;
    uint32_t count;
    bool level;      // последний увиденный уровень
    bool stable;     // подтверждённый уровень
} div_debounce_t;

void div_debounce_init(div_debounce_t *b, uint32_t hold_us, bool level, uint32_t now_us);
void div_debounce_edge(div_debounce_t *b, bool level, uint32_t now_us);   // из прерывания
uint32_t div_debounce_count(div_debounce_t *b, uint32_t now_us);          // из задачи, при закрытом прерывании

#ifdef __cplusplus
}
#endif
