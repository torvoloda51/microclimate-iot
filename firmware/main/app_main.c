// Точка входа. Сейчас собирается стенд B-01…B-04 (docs/tests/PROTO-001…004).
// Управления кранами здесь нет: код платы P1 начинается после допуска схемы (PROJECT_RULES).
#include "bench.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "nvs_flash.h"

void app_main(void)
{
    bench_safe_pins();      // IO38 = 0, IO39 = 1, WDI = 0 — раньше всего остального (B-04)
    ESP_LOGI("sgr", "версия %s, IDF %s", esp_app_get_description()->version, esp_app_get_description()->idf_ver);
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());     // только раздел настроек сети стенда
        ESP_ERROR_CHECK(nvs_flash_init());
    }
    bench_start();
}
