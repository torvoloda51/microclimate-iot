#include "di_valid.h"
#include <string.h>

#ifdef ESP_PLATFORM
#include "esp_attr.h"
#else
#define IRAM_ATTR
#endif

bool div_mcp3208_decode(const uint8_t rx[3], uint16_t *code)
{
    // Кадр: 5 бит команды, такт выборки, нулевой бит, B11…B0 (DS21298E, режим 8-битных посылок).
    // Передача 0000 01SD | DDxx xxxx | xxxx xxxx: нулевой бит — бит 4 второго байта.
    if (rx[1] & 0x10) return false;
    *code = (uint16_t)(((rx[1] & 0x0F) << 8) | rx[2]);
    return true;
}

bool div_sample_ok(const div_sample_t *s)
{
    return s->bus_ok && s->ch4 <= DIV_CH4_MAX && s->ch5 >= DIV_CH5_MIN && s->ch5 <= DIV_CH5_MAX;
}

void div_init(div_t_ *d, uint8_t counters)
{
    memset(d, 0, sizeof *d);
    d->n = counters > DIV_MAX_COUNTERS ? DIV_MAX_COUNTERS : counters;
}

bool div_check(div_t_ *d, uint32_t now, const div_sample_t *s, const uint32_t *raw)
{
    const bool ok = div_sample_ok(s);
    const uint32_t gap = now - d->prev_ms;
    const bool gap_ok = d->have_prev && gap <= DIV_GAP_MAX_MS;

    if (d->have_prev && !gap_ok) d->gaps++;
    if (!ok) d->bad_samples++;

    // Зачёт промежутка: решение принимается до обновления состояния.
    const bool credit = ok && d->prev_ok && gap_ok && d->inputs_valid &&
                        (uint32_t)(d->prev_ms - d->valid_ms) >= DIV_DISCARD_MS;
    for (uint8_t i = 0; i < d->n; i++) {
        const uint32_t delta = raw[i] - d->prev_raw[i];
        if (d->have_prev) {
            if (credit) d->credited[i] += delta;
            else d->discarded[i] += delta;
        }
        d->prev_raw[i] = raw[i];
    }

    if (!ok) {
        d->inputs_valid = false;
        d->returning = false;
    } else if (!d->inputs_valid) {
        // Возврат: 10 с подряд, пауза длиннее 100 мс начинает отсчёт заново.
        if (s->ch5 < DIV_CH5_RETURN) {
            d->returning = false;
        } else if (!d->returning || !gap_ok) {
            d->returning = true;
            d->return_ms = now;
        } else if (now - d->return_ms >= DIV_RETURN_MS) {
            d->inputs_valid = true;
            d->returning = false;
            d->valid_ms = now;
        }
    }
    d->prev_ok = ok;
    d->prev_ms = now;
    d->have_prev = true;
    return d->inputs_valid;
}

void div_debounce_init(div_debounce_t *b, uint32_t hold_us, bool level, uint32_t now_us)
{
    *b = (div_debounce_t){ .hold_us = hold_us, .last_edge_us = now_us, .level = level, .stable = level };
}

static inline __attribute__((always_inline)) void settle(div_debounce_t *b, uint32_t now_us)
{
    if (b->level != b->stable && (uint32_t)(now_us - b->last_edge_us) >= b->hold_us) {
        b->stable = b->level;
        if (b->stable) b->count++;
    }
}

void IRAM_ATTR div_debounce_edge(div_debounce_t *b, bool level, uint32_t now_us)
{
    settle(b, now_us);          // уровень, который держался до этого фронта
    b->level = level;
    b->last_edge_us = now_us;   // любой фронт начинает выдержку заново
}

uint32_t div_debounce_count(div_debounce_t *b, uint32_t now_us)
{
    settle(b, now_us);
    return b->count;
}
