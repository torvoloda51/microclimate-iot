// Модель огорода для тестов: краны, бочка, насос, датчики, память с обрывом питания.
#pragma once
#include "irrigation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long long checks; static int fails;   // в длинном прогоне больше 2 млрд проверок
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("  ОТКАЗ %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

#define T0 (20820u * 86400u)            // 01.01.2027, 00:00 местного времени
#define AT(h, m) (T0 + (h) * 3600u + (m) * 60u)
#define CODE(v) ((uint16_t)((v) / (3.0 * 21 / 4096) + 0.5))

typedef struct {
    irr_t s;
    irr_config_t cfg;
    irr_in_t in;
    // память
    irr_persist_t flash;
    bool have_flash, store_dead;
    int writes, reset_on_write;         // reset_on_write: 1 — сброс сразу после записи, 2 — запись не состоялась
    bool reset_now;
    // вода
    double level;                       // доля бочки, 0…1
    double fill_per_s, drain_per_s;     // скорость долива и расхода
    bool flow_block[4], flow_all_block, leaky;      // нет воды в зоне; течёт при закрытых
    double pulses, leak_lph;            // расход утечки, л/ч; 0 — полный расход
    uint32_t noise_ms;                  // помеха: лишний импульс F1 раз в столько мс
    bool sens_short; int sens_blink_ms; // замкнут +12V_SENS или +24V_SENS; период мигания P17
    uint32_t sens_on_ms, sens_ons, sens_max_ms, sens_run_ms;   // время и число включений P14
    // датчики
    bool t1_dead, port1_dead, soil_dead[4];
    float t1; double soil[4]; double wet_per_min;
    bool auto_floats;
    // журнал
    uint32_t ev[IRR_EV_COUNT];
    uint8_t ev_arg[IRR_EV_COUNT];
    uint32_t open_ms[IRR_VALVES], opens[IRR_VALVES];
    uint32_t water_ms;                  // суммарно открыт хотя бы один из K1…K4, K0
    uint8_t prev;
    uint32_t opened_at[IRR_VALVES];
    int overlap, early_k0;              // нарушения «по одной зоне» и «K0 через 10 с»
} plant_t;

static bool plant_save(void *ctx, const irr_persist_t *n)
{
    plant_t *p = ctx;
    if (p->store_dead) return false;
    p->writes++;
    if (p->reset_on_write == 2) { p->reset_now = true; p->reset_on_write = 0; return false; }
    p->flash = *n;
    p->have_flash = true;
    if (p->reset_on_write == 1) { p->reset_now = true; p->reset_on_write = 0; }
    return true;
}

static void plant_boot(plant_t *p)
{
    irr_persist_t copy = p->flash;
    irr_init(&p->s, &p->cfg, p->have_flash ? &copy : NULL, plant_save, p);
    p->prev = 0;
}

static void plant_init(plant_t *p, uint32_t clock)
{
    memset(p, 0, sizeof *p);
    irr_config_default(&p->cfg);
    p->cfg.power = IRR_PWR_NO_BATT;
    p->cfg.mode = IRR_MODE_AUTO;
    p->cfg.refill_evening = false;
    p->in = (irr_in_t){ .ms = 4294900000u, .clock = clock, .clock_ok = true, .inputs_valid = true, .adc_ok = true,
        .ch4 = CODE(24.0), .io_ready = true, .sens_ok = true, .l1 = true, .l2 = true, .l3 = true, .l4 = true,
        .leak_closed = true, .pump_closed = true, .mains_closed = true, .cabinet_c = 20 };
    p->level = 0.9; p->fill_per_s = 1.0 / 1800; p->drain_per_s = 1.0 / 14400;
    p->auto_floats = true;
    p->t1 = 15;
    for (int i = 0; i < 4; i++) p->soil[i] = 20;
}

static inline void plant_sched(plant_t *p, int h, int m) { p->cfg.sched[0] = (irr_sched_t){ true, (uint16_t)(h * 60 + m), 0x7F }; }

static void plant_events(plant_t *p)
{
    irr_event_t e;
    while (irr_event_pop(&p->s, &e)) { p->ev[e.code]++; p->ev_arg[e.code] = e.arg; }
}

// Сброс контроллера: вода и время продолжаются, состояние — только из памяти.
static void plant_reset(plant_t *p, uint32_t off_s)
{
    plant_events(p);
    p->in.ms += off_s * 1000u;
    p->in.clock += off_s;
    plant_boot(p);
}

static uint32_t frac_ms;
static void plant_step(plant_t *p, uint32_t dt)
{
    irr_in_t *in = &p->in;
    if (p->reset_now) { p->reset_now = false; p->s.out.valves = 0; plant_reset(p, 1); }   // сброс пришёлся на команду
    in->ms += dt;
    if ((frac_ms += dt) >= 1000) { in->clock += frac_ms / 1000; frac_ms %= 1000; }
    const uint8_t v = p->s.out.valves;
    // P17: замыкание видно только при включённом P14
    if (p->sens_short || p->sens_blink_ms) in->sens_ok = !p->sens_short || !p->s.out.sens_power || (p->sens_blink_ms && in->ms / (uint32_t)p->sens_blink_ms % 2);
    const bool pow = p->s.out.sens_power && in->sens_ok && !p->sens_short;
    // вода
    const uint8_t zones = v & 0x0F;
    bool run = false;
    if ((v & IRR_BIT(IRR_K0)) && zones) {
        const int z = __builtin_ctz(zones);
        run = !p->flow_block[z] && !p->flow_all_block && (p->cfg.source != IRR_SRC_BARREL || p->level > 0);
        if (run) { p->soil[z] += p->wet_per_min * dt / 60000.0; p->level -= p->drain_per_s * dt / 1000.0; }
    }
    if (v & IRR_BIT(IRR_KF)) p->level += p->fill_per_s * dt / 1000.0;
    if (p->level < 0) p->level = 0;
    if (pow && in->inputs_valid) {      // без питания F1 молчит
        if (run || p->leaky) p->pulses += !run && p->leak_lph > 0 ? p->leak_lph * 2580 / 3600000.0 * dt : 0.05 * dt;
        if (p->noise_ms && in->ms / p->noise_ms != (in->ms - dt) / p->noise_ms) p->pulses += 1;
        in->flow = (uint32_t)p->pulses;
    }
    if (p->auto_floats) {
        in->l1 = p->level > 0.10; in->l2 = p->level > 0.50; in->l3 = p->level < 0.95; in->l4 = p->level < 0.98;
    }
    // датчики отвечают раз в 30 с
    const bool tick = (in->ms / 30000u) != ((in->ms - dt) / 30000u);
    in->t1_new = tick && pow && !p->t1_dead; in->t1_c = p->t1;
    in->soil_new = 0;
    for (int i = 0; i < 4; i++) {
        in->soil[i] = (uint8_t)p->soil[i];
        if (tick && pow && !p->port1_dead && !p->soil_dead[i]) in->soil_new |= 1u << i;
    }
    irr_step(&p->s, in);
    if (p->reset_now) { p->reset_now = false; p->s.out.valves = 0; plant_reset(p, 1); return; }
    plant_events(p);
    if (p->s.out.sens_power) { if (!p->sens_run_ms) p->sens_ons++; p->sens_on_ms += dt; p->sens_run_ms += dt; if (p->sens_run_ms > p->sens_max_ms) p->sens_max_ms = p->sens_run_ms; }
    else p->sens_run_ms = 0;
    // учёт открытого времени и нарушений
    const uint8_t n = p->s.out.valves;
    for (int i = 0; i < IRR_VALVES; i++) {
        if (n & ~p->prev & IRR_BIT(i)) { p->opens[i]++; p->opened_at[i] = in->ms; }
        if (n & IRR_BIT(i)) p->open_ms[i] += dt;
    }
    if (n & 0x1F) p->water_ms += dt;
    if (__builtin_popcount(n & 0x0F) > 1) p->overlap++;
    if ((n & ~p->prev & IRR_BIT(IRR_K0)) && (n & 0x0F) && in->ms - p->opened_at[__builtin_ctz(n & 0x0F)] < 10000) p->early_k0++;
    if ((n & IRR_BIT(IRR_K0)) && !(n & 0x0F)) p->early_k0++;
    p->prev = n;
}

static inline void run_s(plant_t *p, uint32_t s) { for (uint32_t i = 0; i < s * 10; i++) plant_step(p, 100); }
static inline void run_until(plant_t *p, uint32_t clock) { while (p->in.clock < clock) plant_step(p, 100); }
// Ждать, пока откроется кран; false — не дождались.
static inline bool wait_open(plant_t *p, int v, uint32_t s)
{
    for (uint32_t i = 0; i < s * 10; i++) { if (p->s.out.valves & IRR_BIT(v)) return true; plant_step(p, 100); }
    return p->s.out.valves & IRR_BIT(v);
}
static inline void clear_log(plant_t *p)
{
    memset(p->ev, 0, sizeof p->ev); memset(p->open_ms, 0, sizeof p->open_ms); memset(p->opens, 0, sizeof p->opens); p->water_ms = 0;
    p->sens_on_ms = p->sens_ons = p->sens_max_ms = 0;
}
