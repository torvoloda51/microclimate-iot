#include "bench.h"
#include "di_valid.h"
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_image_format.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "sdkconfig.h"
#include "state_store.h"
#include <stdio.h>
#include <string.h>

static const char *TAG = "bench";
static bench_stat_t S;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool gaps_req;

void bench_safe_pins(void)
{
    // Сначала уровень, потом направление: иначе на выводе будет короткий ложный импульс.
    gpio_set_level(PIN_OUT_EN_REQ, 0);
    gpio_set_level(PIN_FCS_STB, 1);
    gpio_set_level(PIN_WDI, 0);
    const gpio_config_t g = { .pin_bit_mask = 1ULL << PIN_OUT_EN_REQ | 1ULL << PIN_FCS_STB | 1ULL << PIN_WDI, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&g);
}

bench_stat_t bench_stat(void)
{
    portENTER_CRITICAL(&mux);
    bench_stat_t s = S;
    portEXIT_CRITICAL(&mux);
    s.uptime_s = (uint32_t)(esp_timer_get_time() / 1000000);
    s.heap_now = esp_get_free_heap_size();
    s.heap_min = esp_get_minimum_free_heap_size();
    s.heap_int_min = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
    const state_store_stat_t w = state_store_stat();
    s.state_writes = w.writes; s.state_fails = w.fails; s.state_max_us = w.max_us;
    s.gen_pulses = bench_gen_total();
#if CONFIG_BENCH_NET
    bench_net_stat(&s);
#endif
    return s;
}

#if !CONFIG_BENCH_ROLE_GENERATOR
static uint32_t ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

void bench_gaps_test(void) { gaps_req = true; }

// Главная задача управления. WDI переключается только здесь (P1_SPECS, требование 1): раз в 200 мс,
// фронты 0 → 1 идут через 400 мс, предел 1,4 с (P1_CALC §6).
static void control_task(void *arg)
{
    (void)arg;
    static div_t_ dv;
    static irr_persist_t rec = { .version = IRR_PERSIST_VERSION, .marker = IRR_NONE, .cycle_cur = IRR_NONE };
    div_init(&dv, BENCH_DI);
    const bool store = state_store_init();
    irr_persist_t old;
    ESP_LOGI(TAG, "состояние: %s", store && state_store_load(&old) ? "прочитано" : "записи нет");
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
    uint32_t t_wdi = ms(), t_rise = ms(), t_loop = ms(), t_state = ms(), step = 0, t_step = 0;
    bool wdi = false;
    const div_sample_t good = { true, 1560, 3264 }, bad = { true, 1560, 360 };     // АЦП на стенде нет: выборки искусственные
    for (;;) {
        const uint32_t now = ms();
        uint32_t loop = now - t_loop; t_loop = now;
        if (now - t_wdi >= 200) {
            t_wdi = now;
            gpio_set_level(PIN_WDI, wdi = !wdi);
            if (wdi) {
                const uint32_t gap = now - t_rise; t_rise = now;
                portENTER_CRITICAL(&mux);
                S.wdi_edges++; S.wdi_gap_ms = gap; if (gap > S.wdi_gap_max_ms) S.wdi_gap_max_ms = gap;
                portEXIT_CRITICAL(&mux);
            }
        }
        uint32_t raw[BENCH_DI];
        bench_count_read(raw);
        bool skip = false;
        const div_sample_t *smp = &good;
        if (gaps_req && !step) { step = 1; t_step = now; gaps_req = false; ESP_LOGW(TAG, "B-02+: паузы 99, 100, 101, 180 мс, затем негодная выборка"); }
        if (step) {                                                             // B-02+
            static const uint16_t g[] = { 0, 99, 100, 101, 180 };
            if (step <= 4) {
                if (now - t_step < 2000) { /* ровный участок между паузами */ }
                else {
                    bench_count_read(raw); div_check(&dv, ms(), &good, raw);
                    const uint32_t c0 = dv.credited[0], r0 = raw[0], a = ms();
                    while (ms() - a < g[step]) {}                               // пауза без опроса, WDI ждёт не дольше 180 мс
                    bench_count_read(raw); const uint32_t b = ms(); div_check(&dv, b, &good, raw);
                    ESP_LOGW(TAG, "пауза %lu мс: сырых %lu, зачтено %lu", (unsigned long)(b - a), (unsigned long)(raw[0] - r0), (unsigned long)(dv.credited[0] - c0));
                    step++; t_step = ms(); skip = true;
                }
            } else if (now - t_step >= 2000) { smp = &bad; step = 0; ESP_LOGW(TAG, "негодная выборка: зачёт остановлен, возврат через 10 с"); }
        }
        if (!skip) div_check(&dv, now, smp, raw);
        portENTER_CRITICAL(&mux);
        if (S.uptime_s == 0 && loop > 1000) loop = 0;
        if (loop > S.loop_max_ms) S.loop_max_ms = loop;
        memcpy(S.raw, raw, sizeof raw); memcpy(S.credited, dv.credited, sizeof S.credited); memcpy(S.discarded, dv.discarded, sizeof S.discarded);
        S.gaps = dv.gaps; S.bad_samples = dv.bad_samples; S.inputs_valid = dv.inputs_valid;
        portEXIT_CRITICAL(&mux);
        if (store && CONFIG_BENCH_STATE_PERIOD_S && now - t_state >= CONFIG_BENCH_STATE_PERIOD_S * 1000u) {   // B-03+
            t_state = now;
            rec.refill_s++;
            state_store_save(NULL, &rec);
        }
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// Имитация обновления: работающая прошивка копируется во второй раздел, загрузочный раздел не меняется.
static void flash_task(void *arg)
{
    (void)arg;
    const esp_partition_t *from = esp_ota_get_running_partition(), *to = esp_ota_get_next_update_partition(NULL);
    static uint8_t buf[4096];
    if (!to) { ESP_LOGE(TAG, "нет второго раздела"); vTaskDelete(NULL); }
    vTaskDelay(pdMS_TO_TICKS(15000));
    esp_ota_mark_app_valid_cancel_rollback();
    esp_log_level_set("esp_image", ESP_LOG_WARN);
    for (;;) {
        esp_ota_handle_t h;
        const esp_partition_pos_t pos = { .offset = from->address, .size = from->size };
        esp_image_metadata_t m = { 0 };
        const size_t size = esp_image_get_metadata(&pos, &m) == ESP_OK ? m.image_len : 1024 * 1024;
        esp_err_t e = esp_ota_begin(to, OTA_WITH_SEQUENTIAL_WRITES, &h);
        for (size_t o = 0; e == ESP_OK && o < size; o += sizeof buf) {
            const size_t n = size - o < sizeof buf ? size - o : sizeof buf;
            if ((e = esp_partition_read(from, o, buf, n)) == ESP_OK) e = esp_ota_write(h, buf, n);
            portENTER_CRITICAL(&mux); S.ota_kb += n / 1024; portEXIT_CRITICAL(&mux);
        }
        if (e == ESP_OK) e = esp_ota_end(h);
        portENTER_CRITICAL(&mux); S.ota_passes++; portEXIT_CRITICAL(&mux);
        ESP_LOGI(TAG, "проход записи: %s, %u КБ", esp_err_to_name(e), (unsigned)(size / 1024));
        vTaskDelay(pdMS_TO_TICKS(CONFIG_BENCH_FLASH_PERIOD_S > 0 ? CONFIG_BENCH_FLASH_PERIOD_S * 1000 : 100));
    }
}

static void report_task(void *arg)
{
    (void)arg;
    printf("CSV;uptime_s;boots;reset;heap_min;heap_int_min;wdi_gap_max_ms;loop_max_ms;state_writes;state_fails;state_max_us;ota_kb;http;ap;eth;valid;gen;raw1..8;cred1..8\n");
    for (;;) {
        const bench_stat_t s = bench_stat();
        printf("CSV;%lu;%lu;%lu;%lu;%lu;%lu;%lu;%lu;%lu;%lu;%lu;%lu;%lu;%d%d;%d;%lu", (unsigned long)s.uptime_s, (unsigned long)s.boots, (unsigned long)s.reset_reason,
               (unsigned long)s.heap_min, (unsigned long)s.heap_int_min, (unsigned long)s.wdi_gap_max_ms, (unsigned long)s.loop_max_ms, (unsigned long)s.state_writes,
               (unsigned long)s.state_fails, (unsigned long)s.state_max_us, (unsigned long)s.ota_kb, (unsigned long)s.http, (unsigned long)s.ap_clients, s.eth_link, s.eth_ip, s.inputs_valid, (unsigned long)s.gen_pulses);
        for (int i = 0; i < BENCH_DI; i++) printf(";%lu", (unsigned long)s.raw[i]);
        for (int i = 0; i < BENCH_DI; i++) printf(";%lu", (unsigned long)s.credited[i]);
        printf("\n");
        vTaskDelay(pdMS_TO_TICKS(s.uptime_s < 120 ? 5000 : 60000));
    }
}

#if CONFIG_BENCH_RESET_PERIOD_S
static void reset_task(void *arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(CONFIG_BENCH_RESET_PERIOD_S * 1000));
    ESP_LOGW(TAG, "B-04: сброс, способ %lu", (unsigned long)(S.boots % 3));
    switch (S.boots % 3) {
        case 1: esp_restart();
        case 2: abort();                                                        // паника
        default: ESP_ERROR_CHECK(esp_task_wdt_add(NULL)); for (;;) {}           // сторож задач, 5 с
    }
}
#endif

#endif

void bench_start(void)
{
#if CONFIG_BENCH_ROLE_GENERATOR
    ESP_LOGI(TAG, "роль: генератор");
    bench_gen_start();
    return;
#else
    nvs_handle_t h;
    S.reset_reason = esp_reset_reason();
    if (nvs_open("bench", NVS_READWRITE, &h) == ESP_OK) {
        nvs_get_u32(h, "boots", &S.boots);
        nvs_set_u32(h, "boots", ++S.boots);
        nvs_commit(h);
        nvs_close(h);
    }
    ESP_LOGI(TAG, "роль: проверяемая плата, запуск №%lu, причина сброса %lu", (unsigned long)S.boots, (unsigned long)S.reset_reason);
    bench_count_init();
    xTaskCreatePinnedToCore(control_task, "control", 6144, NULL, configMAX_PRIORITIES - 3, NULL, 1);
#if CONFIG_BENCH_GEN_SELF
    bench_gen_start();
#endif
#if CONFIG_BENCH_NET
    bench_net_start();
#endif
#if CONFIG_BENCH_FLASH_PERIOD_S >= 0
    xTaskCreatePinnedToCore(flash_task, "flash", 4096, NULL, 3, NULL, 0);
#endif
    xTaskCreate(report_task, "report", 4096, NULL, 2, NULL);
#if CONFIG_BENCH_RESET_PERIOD_S
    xTaskCreate(reset_task, "reset", 3072, NULL, 4, NULL);
#endif
#endif
}
