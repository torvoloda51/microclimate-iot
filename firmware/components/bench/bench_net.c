// B-01: Wi-Fi в режиме точки доступа, веб и W5500 одновременно.
#include "bench.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_eth.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "sdkconfig.h"
#include <stdio.h>
#include <string.h>
#if CONFIG_BENCH_ETH
#include "esp_eth_mac_w5500.h"
#include "esp_eth_phy_w5500.h"
#endif

static const char *TAG = "net";
static volatile uint32_t http_n, ap_n;
static volatile bool link_up, got_ip;

void bench_net_stat(bench_stat_t *s) { s->http = http_n; s->ap_clients = ap_n; s->eth_link = link_up; s->eth_ip = got_ip; }

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    if (base == WIFI_EVENT && id == WIFI_EVENT_AP_STACONNECTED) ap_n++;
    else if (base == WIFI_EVENT && id == WIFI_EVENT_AP_STADISCONNECTED && ap_n) ap_n--;
    else if (base == ETH_EVENT && id == ETHERNET_EVENT_CONNECTED) link_up = true;
    else if (base == ETH_EVENT && id == ETHERNET_EVENT_DISCONNECTED) link_up = got_ip = false;
    else if (base == IP_EVENT && id == IP_EVENT_ETH_GOT_IP) {
        got_ip = true;
        ESP_LOGI(TAG, "Ethernet: http://" IPSTR "/", IP2STR(&((ip_event_got_ip_t *)data)->ip_info.ip));
    }
}

static esp_err_t page(httpd_req_t *r)
{
    http_n++;
    static const char html[] =
        "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>SGR, стенд</title>"
        "<style>body{font:16px sans-serif;margin:16px;max-width:640px}td{padding:2px 12px 2px 0}</style><h1>SGR, стенд</h1>"
        "<table id=t></table><p><button onclick=\"fetch('/gaps',{method:'POST'})\">B-02+: паузы и негодная выборка</button>"
        "<script>async function f(){try{let j=await(await fetch('/status')).json();t.innerHTML=Object.entries(j).map(([k,v])=>"
        "'<tr><td>'+k+'<td>'+v).join('')}catch(e){}setTimeout(f,1000)}f()</script>";
    httpd_resp_set_type(r, "text/html");
    return httpd_resp_send(r, html, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t status(httpd_req_t *r)
{
    http_n++;
    const bench_stat_t s = bench_stat();
    char b[1100];
    int n = snprintf(b, sizeof b, "{\"uptime_s\":%lu,\"boots\":%lu,\"reset\":%lu,\"heap_now\":%lu,\"heap_min\":%lu,\"heap_int_min\":%lu,\"wdi_gap_max_ms\":%lu,\"loop_max_ms\":%lu,"
        "\"state_writes\":%lu,\"state_fails\":%lu,\"state_max_us\":%lu,\"ota_passes\":%lu,\"ota_kb\":%lu,\"http\":%lu,\"ap\":%lu,\"eth_link\":%d,\"eth_ip\":%d,\"valid\":%d,\"gaps\":%lu,\"bad\":%lu,\"gen\":%lu,\"raw\":[",
        (unsigned long)s.uptime_s, (unsigned long)s.boots, (unsigned long)s.reset_reason, (unsigned long)s.heap_now, (unsigned long)s.heap_min, (unsigned long)s.heap_int_min, (unsigned long)s.wdi_gap_max_ms,
        (unsigned long)s.loop_max_ms, (unsigned long)s.state_writes, (unsigned long)s.state_fails, (unsigned long)s.state_max_us, (unsigned long)s.ota_passes, (unsigned long)s.ota_kb, (unsigned long)s.http,
        (unsigned long)s.ap_clients, s.eth_link, s.eth_ip, s.inputs_valid, (unsigned long)s.gaps, (unsigned long)s.bad_samples, (unsigned long)s.gen_pulses);
    for (int i = 0; i < BENCH_DI; i++) n += snprintf(b + n, sizeof b - n, "%s%lu", i ? "," : "", (unsigned long)s.raw[i]);
    n += snprintf(b + n, sizeof b - n, "],\"credited\":[");
    for (int i = 0; i < BENCH_DI; i++) n += snprintf(b + n, sizeof b - n, "%s%lu", i ? "," : "", (unsigned long)s.credited[i]);
    n += snprintf(b + n, sizeof b - n, "]}");
    httpd_resp_set_type(r, "application/json");
    return httpd_resp_send(r, b, n);
}

static esp_err_t gaps(httpd_req_t *r) { http_n++; bench_gaps_test(); return httpd_resp_sendstr(r, "ok"); }

// Пароль точки доступа создаётся при первом запуске и в репозиторий не попадает.
static void ap_password(char out[13])
{
    nvs_handle_t h;
    size_t n = 13;
    ESP_ERROR_CHECK(nvs_open("bench", NVS_READWRITE, &h));
    if (nvs_get_str(h, "ap_pass", out, &n) != ESP_OK) {
        static const char abc[] = "abcdefghjkmnpqrstuvwxyz23456789";
        for (int i = 0; i < 12; i++) out[i] = abc[esp_random() % (sizeof abc - 1)];
        out[12] = 0;
        nvs_set_str(h, "ap_pass", out);
        nvs_commit(h);
    }
    nvs_close(h);
}

static void wifi_start(void)
{
    esp_netif_create_default_wifi_ap();
    const wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&ic));
    wifi_config_t c = { .ap = { .ssid = "SGR-BENCH", .ssid_len = 9, .channel = 6, .max_connection = 4, .authmode = WIFI_AUTH_WPA2_PSK } };
    char pass[13];
    ap_password(pass);
    memcpy(c.ap.password, pass, sizeof pass);
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &c));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_LOGI(TAG, "точка доступа SGR-BENCH, пароль %s, http://192.168.4.1/", pass);
}

#if CONFIG_BENCH_ETH
static esp_err_t eth_start(void)
{
#if CONFIG_BENCH_ETH_RST_GPIO >= 0
    // Низкий уровень не меньше 500 мкс (DATASHEETS, W5500)
    gpio_set_level(CONFIG_BENCH_ETH_RST_GPIO, 0);
    gpio_set_direction(CONFIG_BENCH_ETH_RST_GPIO, GPIO_MODE_OUTPUT);
    vTaskDelay(pdMS_TO_TICKS(2));
    gpio_set_level(CONFIG_BENCH_ETH_RST_GPIO, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
#endif
    const spi_bus_config_t bus = { .mosi_io_num = PIN_ETH_MOSI, .miso_io_num = PIN_ETH_MISO, .sclk_io_num = PIN_ETH_SCLK, .quadwp_io_num = -1, .quadhd_io_num = -1 };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO), TAG, "SPI2");
    spi_device_interface_config_t dev = { .mode = 0, .clock_speed_hz = 20 * 1000 * 1000, .spics_io_num = PIN_ETH_CS, .queue_size = 20 };
    eth_w5500_config_t wc = ETH_W5500_DEFAULT_CONFIG(SPI2_HOST, &dev);
    wc.base.int_gpio_num = PIN_ETH_INT;
    const eth_mac_config_t mc = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t pc = ETH_PHY_DEFAULT_CONFIG();
    pc.reset_gpio_num = -1;
    esp_eth_mac_t *mac = esp_eth_mac_new_w5500(&wc, &mc);
    esp_eth_phy_t *phy = esp_eth_phy_new_w5500(&pc);
    if (!mac || !phy) return ESP_FAIL;
    const esp_eth_config_t ec = ETH_DEFAULT_CONFIG(mac, phy);
    esp_eth_handle_t h = NULL;
    ESP_RETURN_ON_ERROR(esp_eth_driver_install(&ec, &h), TAG, "W5500 не отвечает");
    uint8_t addr[6];
    ESP_ERROR_CHECK(esp_read_mac(addr, ESP_MAC_ETH));
    ESP_RETURN_ON_ERROR(esp_eth_ioctl(h, ETH_CMD_S_MAC_ADDR, addr), TAG, "MAC");
    const esp_netif_config_t nc = ESP_NETIF_DEFAULT_ETH();
    esp_netif_t *netif = esp_netif_new(&nc);
    ESP_RETURN_ON_ERROR(esp_netif_attach(netif, esp_eth_new_netif_glue(h)), TAG, "netif");
    return esp_eth_start(h);
}
#endif

void bench_net_start(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_event_handler_register(ESP_EVENT_ANY_BASE, ESP_EVENT_ANY_ID, on_event, NULL));
    wifi_start();
#if CONFIG_BENCH_ETH
    if (eth_start() != ESP_OK) ESP_LOGE(TAG, "W5500 не запущен: B-01 без Ethernet не засчитывать");
#endif
    httpd_handle_t srv = NULL;
    httpd_config_t hc = HTTPD_DEFAULT_CONFIG();
    hc.stack_size = 6144;
    hc.lru_purge_enable = true;
    ESP_ERROR_CHECK(httpd_start(&srv, &hc));
    const httpd_uri_t u[] = { { .uri = "/", .method = HTTP_GET, .handler = page }, { .uri = "/status", .method = HTTP_GET, .handler = status },
                              { .uri = "/gaps", .method = HTTP_POST, .handler = gaps } };
    for (size_t i = 0; i < sizeof u / sizeof *u; i++) ESP_ERROR_CHECK(httpd_register_uri_handler(srv, &u[i]));
}
