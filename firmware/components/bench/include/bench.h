// Стенд B-01…B-04, docs/tests/ACCEPTANCE.md. Выводы — как на плате P1 (docs/hardware/P1_SPECS.md, GPIO).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PIN_WDI 2
#define PIN_OUT_EN_REQ 38
#define PIN_FCS_STB 39
#define PIN_DI { 4, 5, 6, 7, 15, 16, 17, 18 }   // DI1…DI8; DI1 — F1, DI8 — ветер
#define PIN_ETH_CS 10
#define PIN_ETH_MOSI 11
#define PIN_ETH_SCLK 12
#define PIN_ETH_MISO 13
#define PIN_ETH_INT 14
#define PIN_GEN { 40, 41, 42, 47 }              // генератор стенда: на P1 это RS-485, на стенде свободны
#define BENCH_DI 8

typedef struct {
    uint32_t uptime_s, boots, reset_reason;
    uint32_t heap_min, heap_int_min, heap_now;
    uint32_t raw[BENCH_DI], credited[BENCH_DI], discarded[BENCH_DI], gaps, bad_samples;
    bool inputs_valid;
    uint32_t wdi_edges, wdi_gap_ms, wdi_gap_max_ms;     // между фронтами 0 → 1
    uint32_t loop_max_ms;                               // наибольшая пауза главной задачи
    uint32_t state_writes, state_fails, state_max_us;
    uint32_t ota_passes, ota_kb;
    uint32_t http, ap_clients; bool eth_link, eth_ip;
    uint32_t gen_pulses;
} bench_stat_t;

void bench_safe_pins(void);
void bench_start(void);
bench_stat_t bench_stat(void);
void bench_gaps_test(void);         // B-02+: паузы 99 / 100 / 101 / 180 мс и негодные выборки

// внутреннее
void bench_count_init(void);
void bench_count_read(uint32_t raw[BENCH_DI]);
void bench_gen_start(void);
uint32_t bench_gen_total(void);
void bench_net_start(void);
void bench_net_stat(bench_stat_t *s);
