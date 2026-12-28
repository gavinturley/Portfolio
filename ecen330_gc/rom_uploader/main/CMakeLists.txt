idf_component_register(SRCS "main.c" INCLUDE_DIRS "."
    REQUIRES esp_wifi esp_http_server fatfs nvs_flash esp_netif esp_event
             sdmmc esp_driver_sdspi esp_driver_spi esp_driver_gpio)
