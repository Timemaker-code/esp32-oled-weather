idf_component_register(SRCS "main.c" "i2c_drv.c" "oled_drv.c" "oled_gfx.c" "wifi_drv.c" "weather.c"
                    INCLUDE_DIRS "."
                    REQUIRES nvs_flash esp_wifi esp_event esp_netif esp_http_client esp_driver_i2c esp_driver_gpio)