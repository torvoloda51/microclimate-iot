// Генератор стенда на RMT. Число импульсов задаёт железо: пачка 40 периодов × 1000 повторов = 40 000 импульсов,
// от загрузки процессора и записи Flash оно не зависит.
#include "bench.h"
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#define PERIODS 40
#define LOOPS 1000
static const char *TAG = "gen";
static const int pins[4] = PIN_GEN;
static volatile uint32_t total;
static DRAM_ATTR rmt_symbol_word_t sym[4][PERIODS];

static int fill_1khz(rmt_symbol_word_t *s)
{
    for (int i = 0; i < PERIODS; i++) s[i] = (rmt_symbol_word_t){ .level0 = 1, .duration0 = 500, .level1 = 0, .duration1 = 500 };
    return PERIODS;
}

#if CONFIG_BENCH_WIND_BOUNCE
// Два оборота вертушки по 50 мс. Каждый фронт — с дребезгом 1–5 мс из случайных импульсов 50…900 мкс.
static int fill_bounce(rmt_symbol_word_t *s)
{
    int n = 0;
    for (int rev = 0; rev < 2; rev++) for (int lv = 1; lv >= 0; lv--) {
        uint32_t spent = 0;
        const uint32_t len = 1000 + esp_random() % 4000;
        while (spent < len && n < (rev * 2 + 2 - lv) * (PERIODS / 4) - 1) {
            const uint32_t a = 50 + esp_random() % 850, b = 50 + esp_random() % 850;
            if (spent + a + b > 5000) break;
            s[n++] = (rmt_symbol_word_t){ .level0 = lv, .duration0 = a, .level1 = !lv, .duration1 = b };
            spent += a + b;
        }
        s[n++] = (rmt_symbol_word_t){ .level0 = lv, .duration0 = 10000, .level1 = lv, .duration1 = 15000 - spent };
    }
    return n;
}
#endif

static void task(void *arg)
{
    (void)arg;
    rmt_channel_handle_t ch[4];
    rmt_encoder_handle_t enc[4];
    const rmt_copy_encoder_config_t ec = {};
    for (int i = 0; i < 4; i++) {
        const rmt_tx_channel_config_t c = { .gpio_num = pins[i], .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 1000000,
                                            .mem_block_symbols = 48, .trans_queue_depth = 2 };
        ESP_ERROR_CHECK(rmt_new_tx_channel(&c, &ch[i]));
        ESP_ERROR_CHECK(rmt_new_copy_encoder(&ec, &enc[i]));
        ESP_ERROR_CHECK(rmt_enable(ch[i]));
    }
    vTaskDelay(pdMS_TO_TICKS(3000));            // проверяемая плата успевает включить счёт
    for (;;) {
#if CONFIG_BENCH_WIND_BOUNCE
        const int loops = 400;                  // 40 с, 800 оборотов
        int n[4]; for (int i = 0; i < 4; i++) n[i] = i == 3 ? fill_bounce(sym[i]) : fill_1khz(sym[i]);
#else
        const int loops = LOOPS;
        int n[4]; for (int i = 0; i < 4; i++) n[i] = fill_1khz(sym[i]);
#endif
        for (int i = 0; i < 4; i++) {
            const rmt_transmit_config_t t = { .loop_count = loops, .flags.eot_level = 0 };
            ESP_ERROR_CHECK(rmt_transmit(ch[i], enc[i], sym[i], (size_t)n[i] * sizeof sym[0][0], &t));
        }
        for (int i = 0; i < 4; i++) rmt_tx_wait_all_done(ch[i], -1);
        total += (uint32_t)loops * PERIODS;
        ESP_LOGI(TAG, "пачка закончена: на IO%d, IO%d, IO%d всего %lu импульсов каждый, на IO%d — %lu", pins[0], pins[1], pins[2],
                 (unsigned long)total, pins[3],
#if CONFIG_BENCH_WIND_BOUNCE
                 (unsigned long)(total / PERIODS * 2));
#else
                 (unsigned long)total);
#endif
        vTaskDelay(pdMS_TO_TICKS(5000));        // тишина 5 с: в это время сравнивать счёт
    }
}

void bench_gen_start(void) { xTaskCreatePinnedToCore(task, "gen", 4096, NULL, 5, NULL, 0); }
uint32_t bench_gen_total(void) { return total; }
