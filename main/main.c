/**
 * @file main.c
 * @brief 主程序 — 连接 WiFi → 获取天气 → OLED 显示
 * 
 * 修改 UI 只需编辑此文件中的页面函数。
 * 添加新页面：写一个 page_xxx() 并在 switch 中添加分支。
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "oled_drv.h"
#include "oled_gfx.h"
#include "wifi_drv.h"
#include "weather.h"

static const char *TAG = "main";
static weather_data_t s_weather;  /**< 全局天气数据，定时刷新 */

/** 上次刷新时间（ms），用于控制刷新间隔 */
static uint32_t s_last_fetch_ms = 0;
#define WEATHER_REFRESH_MS  (60 * 60 * 1000)  // 1 小时刷新一次

// =========================== UI 页面 ===========================

/** 页面1：设备信息 */
static void page_info(void)
{
    oled_clear();
    oled_frame(0, 0, 128, 64);
    oled_hline(10, 12, 108);
    oled_text(20, 2, "ESP32-C3 OLED");
    oled_text(10, 20, "SSD1306 128x64");
    oled_text(10, 30, "I2C GPIO8/9");
    oled_text(10, 40, "Hello World!");
    oled_text(10, 54, "2026-07-01");
}

/** 页面2：天气显示（天气描述 + 城市 + 温度 + 湿度） */
static void page_weather(void)
{
    oled_clear();
    oled_frame(0, 0, 128, 64);
    oled_text(8, 3, "Weather");

    // 城市
    oled_text(8, 14, s_weather.city[0] ? s_weather.city : "---");

    // 天气描述（晴/多云/雨...）
    if (s_weather.weather[0]) {
        oled_text(8, 25, s_weather.weather);
    }

    // 温度
    char line[24];
    snprintf(line, sizeof(line), "%.1f C", s_weather.temperature);
    oled_text(8, 37, line);

    // 湿度
    snprintf(line, sizeof(line), "Humi: %.0f%%", s_weather.humidity);
    oled_text(8, 50, line);

    // 更新提示
    oled_text(80, 55, "1h auto");
}

/** 页面3：连接状态 */
static void page_status(void)
{
    oled_clear();
    oled_frame(0, 0, 128, 64);
    oled_text(10, 5,  "=== STATUS ===");
    oled_text(10, 20, wifi_drv_is_connected() ? "WiFi:  OK" : "WiFi:  OFF");
    oled_text(10, 32, s_weather.city[0] ? "City:  OK" : "City:  N/A");
    oled_text(10, 44, "Refresh: 10min");
    oled_text(10, 56, "Press RST to reset");
}

/**
 * @brief 显示"连接中"画面（启动时）
 */
static void page_connecting(const char *msg)
{
    oled_clear();
    oled_frame(0, 0, 128, 64);
    oled_text(10, 15, "Connecting...");
    oled_text(10, 30, msg);
    oled_flush();
}

// =========================== 天气更新任务 ===========================

/**
 * @brief 更新天气数据（阻塞，约 2-5 秒）
 * 
 * 失败时保留上次有效数据，不清零。
 */
static void update_weather(void)
{
    weather_data_t new_data;
    esp_err_t err = weather_fetch(&new_data);
    if (err == ESP_OK) {
        s_weather = new_data;   // 更新成功
        ESP_LOGI(TAG, "Weather updated: %s %.1fC %.0f%%",
                 s_weather.city, s_weather.temperature, s_weather.humidity);
    } else {
        ESP_LOGW(TAG, "Weather fetch failed, keeping old data");
        // 如果 city 还为空，标记为失败
        if (!s_weather.city[0]) {
            snprintf(s_weather.city, sizeof(s_weather.city), "Offline");
        }
    }
}

// =========================== 主程序 ===========================

void app_main(void)
{
    // 1. 初始化 OLED
    oled_init();
    ESP_LOGI(TAG, "OLED ready");

    // 2. 连接 WiFi
    page_connecting("WiFi...");
    wifi_drv_init();
    bool wifi_ok = wifi_drv_wait_connected();

    // 3. 获取天气
    if (wifi_ok) {
        page_connecting("Fetching weather...");
        vTaskDelay(pdMS_TO_TICKS(500));  // 让屏幕显示稳定
        update_weather();
    } else {
        ESP_LOGE(TAG, "WiFi failed, weather unavailable");
        snprintf(s_weather.city, sizeof(s_weather.city), "No WiFi");
    }

    ESP_LOGI(TAG, "System ready!");

    // 4. 循环显示页面
    int page = 0;
    uint32_t now;
    while (1) {
        // 每 10 分钟刷新天气（不阻塞主循环）
        now = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (wifi_ok && (now - s_last_fetch_ms > WEATHER_REFRESH_MS)) {
            s_last_fetch_ms = now;
            update_weather();
        }

        switch (page) {
            case 0: page_info();    break;
            case 1: page_weather(); break;
            case 2: page_status();  break;
        }
        oled_flush();
        page = (page + 1) % 3;
        vTaskDelay(pdMS_TO_TICKS(4000));
    }
}