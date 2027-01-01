#include "state_store.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <string.h>

static const char *TAG = "state";
static nvs_handle_t h;
static bool ready;
static state_store_stat_t st;

bool state_store_init(void)
{
    esp_err_t e = nvs_flash_init_partition("state");
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGE(TAG, "раздел повреждён (%s), очищен: аварии и лимиты сброшены", esp_err_to_name(e));
        if (nvs_flash_erase_partition("state") != ESP_OK) return false;
        e = nvs_flash_init_partition("state");
    }
    if (e != ESP_OK || (e = nvs_open_from_partition("state", "irr", NVS_READWRITE, &h)) != ESP_OK) {
        ESP_LOGE(TAG, "нет доступа: %s", esp_err_to_name(e));
        return false;
    }
    return ready = true;
}

bool state_store_load(irr_persist_t *p)
{
    size_t n = sizeof *p;
    return ready && nvs_get_blob(h, "p", p, &n) == ESP_OK && n == sizeof *p && p->version == IRR_PERSIST_VERSION;
}

bool state_store_save(void *ctx, const irr_persist_t *p)
{
    (void)ctx;
    const int64_t t0 = esp_timer_get_time();
    irr_persist_t back;
    size_t n = sizeof back;
    const bool ok = ready && nvs_set_blob(h, "p", p, sizeof *p) == ESP_OK && nvs_commit(h) == ESP_OK &&
                    nvs_get_blob(h, "p", &back, &n) == ESP_OK && n == sizeof back && !memcmp(&back, p, n);
    st.last_us = (uint32_t)(esp_timer_get_time() - t0);
    if (st.last_us > st.max_us) st.max_us = st.last_us;
    st.writes++;
    if (!ok) { st.fails++; ESP_LOGE(TAG, "запись не подтверждена"); }
    return ok;
}

state_store_stat_t state_store_stat(void) { return st; }
