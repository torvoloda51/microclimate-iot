// B-02: четыре входа на PCNT (DI1…DI4), четыре на прерываниях (DI5…DI8).
// DI8 — ветер: он на прерывании, потому что фильтр PCNT не длиннее 13 мкс и дребезг 1–5 мс не убирает.
#include "bench.h"
#include "di_valid.h"
#include "driver/gpio.h"
#include "driver/pulse_cnt.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_intr_alloc.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "sdkconfig.h"

#define WIND_HOLD_US 6000       // больше дребезга 5 мс из ACCEPTANCE B-02; даёт до 80 оборотов в секунду
#define PCNT_LIMIT 30000

static const int pins[BENCH_DI] = PIN_DI;
static pcnt_unit_handle_t unit[4];
static DRAM_ATTR volatile uint32_t isr_count[4];
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static DRAM_ATTR div_debounce_t wind;

static void IRAM_ATTR on_edge(void *arg) { isr_count[(uint32_t)arg]++; }

static void IRAM_ATTR on_wind(void *arg)
{
    (void)arg;
    portENTER_CRITICAL_ISR(&mux);
    div_debounce_edge(&wind, gpio_get_level(18), (uint32_t)esp_timer_get_time());
    portEXIT_CRITICAL_ISR(&mux);
}

void bench_count_init(void)
{
    for (int i = 0; i < 4; i++) {
        const pcnt_unit_config_t uc = { .low_limit = -1, .high_limit = PCNT_LIMIT, .flags.accum_count = true };
        ESP_ERROR_CHECK(pcnt_new_unit(&uc, &unit[i]));
        const pcnt_glitch_filter_config_t f = { .max_glitch_ns = 1000 };
        ESP_ERROR_CHECK(pcnt_unit_set_glitch_filter(unit[i], &f));
        const pcnt_chan_config_t cc = { .edge_gpio_num = pins[i], .level_gpio_num = -1 };
        pcnt_channel_handle_t ch;
        ESP_ERROR_CHECK(pcnt_new_channel(unit[i], &cc, &ch));
        ESP_ERROR_CHECK(pcnt_channel_set_edge_action(ch, PCNT_CHANNEL_EDGE_ACTION_INCREASE, PCNT_CHANNEL_EDGE_ACTION_HOLD));
        ESP_ERROR_CHECK(pcnt_unit_add_watch_point(unit[i], PCNT_LIMIT));    // накопление при переполнении
        ESP_ERROR_CHECK(pcnt_unit_enable(unit[i]));
        ESP_ERROR_CHECK(pcnt_unit_clear_count(unit[i]));
        ESP_ERROR_CHECK(pcnt_unit_start(unit[i]));
        gpio_pulldown_en(pins[i]);
    }
    ESP_ERROR_CHECK(gpio_install_isr_service(ESP_INTR_FLAG_IRAM | ESP_INTR_FLAG_LEVEL3));
    div_debounce_init(&wind, WIND_HOLD_US, false, (uint32_t)esp_timer_get_time());
    for (int i = 4; i < BENCH_DI; i++) {
#if CONFIG_BENCH_WIND_BOUNCE
        const bool w = i == 7;
#else
        const bool w = false;
#endif
        const gpio_config_t g = { .pin_bit_mask = 1ULL << pins[i], .mode = GPIO_MODE_INPUT, .pull_down_en = 1,
                                  .intr_type = w ? GPIO_INTR_ANYEDGE : GPIO_INTR_POSEDGE };
        ESP_ERROR_CHECK(gpio_config(&g));
        ESP_ERROR_CHECK(gpio_isr_handler_add(pins[i], w ? on_wind : on_edge, (void *)(uint32_t)(i - 4)));
    }
}

void bench_count_read(uint32_t raw[BENCH_DI])
{
    for (int i = 0; i < 4; i++) { int v = 0; pcnt_unit_get_count(unit[i], &v); raw[i] = (uint32_t)v; }
    for (int i = 0; i < 4; i++) raw[4 + i] = isr_count[i];
#if CONFIG_BENCH_WIND_BOUNCE
    portENTER_CRITICAL(&mux);
    raw[7] = div_debounce_count(&wind, (uint32_t)esp_timer_get_time());
    portEXIT_CRITICAL(&mux);
#endif
}
