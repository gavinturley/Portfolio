#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "driver/gpio.h"
#include "driver/sdspi_host.h"
#include "driver/spi_master.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_vfs_fat.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include "sdmmc_cmd.h"

#define ROM_DIR "/sd/roms/nes"

static const char PAGE[] =
    "<meta name=viewport content='width=device-width'>"
    "<h2>Add NES games</h2><input type=file id=f multiple accept='.nes'>"
    "<button onclick=go()>Upload</button><pre id=log></pre><script>"
    "async function go(){for(const x of f.files){"
    "const n=x.name.replace(/[^A-Za-z0-9._-]/g,'_');"
    "try{const r=await fetch('/upload?name='+n,{method:'POST',body:x});"
    "log.textContent+=n+': '+await r.text()+'\\n'}"
    "catch(e){log.textContent+=n+': failed\\n'}}"
    "log.textContent+='Done\\n'}</script>";

static esp_err_t page_get(httpd_req_t *req)
{
    return httpd_resp_sendstr(req, PAGE);
}

static esp_err_t upload_post(httpd_req_t *req)
{
    char query[200], name[128], path[160], buf[1024];

    if (httpd_req_get_url_query_str(req, query, sizeof query) != ESP_OK ||
        httpd_query_key_value(query, "name", name, sizeof name) != ESP_OK ||
        strchr(name, '/') || name[0] == '.')
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "bad name");

    snprintf(path, sizeof path, ROM_DIR "/%s", name);
    FILE *f = fopen(path, "wb");
    if (!f)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "cannot open file");

    int left = req->content_len;
    while (left > 0) {
        int n = httpd_req_recv(req, buf, left < sizeof buf ? left : sizeof buf);
        if (n == HTTPD_SOCK_ERR_TIMEOUT)
            continue;
        if (n <= 0 || fwrite(buf, 1, n, f) != n)
            break;
        left -= n;
    }

    if (fclose(f) != 0 || left > 0) {
        unlink(path);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "upload failed");
    }
    printf("Saved %s\n", path);
    return httpd_resp_sendstr(req, "saved");
}

static void mount_sd(void)
{
    // Keep the LCD (CS 5) off the shared SPI bus
    gpio_set_direction(5, GPIO_MODE_OUTPUT);
    gpio_set_level(5, 1);

    spi_bus_config_t bus = {
        .mosi_io_num = 23, .miso_io_num = 19, .sclk_io_num = 18,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
    };
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    ESP_ERROR_CHECK(spi_bus_initialize(host.slot, &bus, SDSPI_DEFAULT_DMA));

    sdspi_device_config_t dev = SDSPI_DEVICE_CONFIG_DEFAULT();
    dev.gpio_cs = 22;
    dev.host_id = host.slot;

    esp_vfs_fat_mount_config_t cfg = {
        .format_if_mount_failed = false, .max_files = 4,
    };
    sdmmc_card_t *card;
    ESP_ERROR_CHECK(esp_vfs_fat_sdspi_mount("/sd", &host, &dev, &cfg, &card));

    mkdir("/sd/roms", 0775);
    mkdir(ROM_DIR, 0775);
}

static void start_wifi(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    wifi_config_t ap = { .ap = {
        .ssid = "GameUploader", .password = "games1234",
        .max_connection = 2, .authmode = WIFI_AUTH_WPA2_PSK,
    } };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());
}

void app_main(void)
{
    mount_sd();
    start_wifi();

    httpd_handle_t server;
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = 8192;
    ESP_ERROR_CHECK(httpd_start(&server, &cfg));

    httpd_uri_t get = { .uri = "/", .method = HTTP_GET, .handler = page_get };
    httpd_uri_t post = { .uri = "/upload", .method = HTTP_POST, .handler = upload_post };
    httpd_register_uri_handler(server, &get);
    httpd_register_uri_handler(server, &post);
    printf("Ready: join GameUploader, open http://192.168.4.1\n");
}
