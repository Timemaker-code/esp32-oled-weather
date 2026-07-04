/**
 * @file weather.c
 * @brief 天气数据获取实现
 *
 * 使用高德地图 Web API（HTTP，无需 HTTPS）：
 *   GET ?key=xxx&city=汕尾&extensions=base
 *   返回温度、湿度、天气描述等
 */

#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "esp_http_client.h"
#include "weather.h"

static const char *TAG = "weather";

#define HTTP_BUF_SIZE   2048

/**
 * @brief 在 JSON 中查找 "key":" 并提取字符串值
 */
static bool json_get_str(const char *json, const char *key, char *out, size_t out_size)
{
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\":\"", key);
    const char *s = strstr(json, pat);
    if (!s) return false;
    s += strlen(pat);
    const char *e = strchr(s, '"');
    if (!e) return false;
    size_t len = (size_t)(e - s);
    if (len >= out_size) len = out_size - 1;
    strncpy(out, s, len);
    out[len] = '\0';
    return true;
}

/**
 * @brief 在 JSON 中查找 "key": 并提取浮点数
 */
static bool json_get_float(const char *json, const char *key, float *out)
{
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\":", key);
    const char *s = strstr(json, pat);
    if (!s) return false;
    *out = strtof(s + strlen(pat), NULL);
    return true;
}

/**
 * @brief HTTP GET 请求，读取响应到缓冲区
 */
static esp_err_t http_get(const char *url, char *buf, size_t buf_size)
{
    esp_http_client_config_t cfg = { .url = url, .timeout_ms = 10000 };
    esp_http_client_handle_t c = esp_http_client_init(&cfg);
    if (!c) return ESP_FAIL;

    esp_err_t err = esp_http_client_open(c, 0);
    if (err != ESP_OK) {
        esp_http_client_cleanup(c);
        return err;
    }

    esp_http_client_fetch_headers(c);
    int total = 0, r;
    do {
        int space = buf_size - total - 1;
        if (space <= 0) break;
        r = esp_http_client_read(c, buf + total, space);
        if (r > 0) total += r;
    } while (r > 0);

    buf[total] = '\0';
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    return ESP_OK;
}

esp_err_t weather_fetch(weather_data_t *data)
{
    if (!data) return ESP_ERR_INVALID_ARG;
    memset(data, 0, sizeof(weather_data_t));

    // 检查 API Key 是否已设置
    if (strcmp(AMAP_API_KEY, "YOUR_KEY_HERE") == 0) {
        ESP_LOGE(TAG, "Please set AMAP_API_KEY in weather.h first!");
        snprintf(data->city, sizeof(data->city), "Set API Key!");
        return ESP_FAIL;
    }

    char buf[HTTP_BUF_SIZE];
    char url[512];

    // 调用高德天气 API（实况天气）
    snprintf(url, sizeof(url),
             "http://restapi.amap.com/v3/weather/weatherInfo?"
             "key=%s&city=%s&extensions=base&output=JSON",
             AMAP_API_KEY, CITY_ZH);

    ESP_LOGI(TAG, "Fetching weather for %s...", CITY_ZH);
    esp_err_t err = http_get(url, buf, sizeof(buf));
    if (err != ESP_OK) {
        snprintf(data->city, sizeof(data->city), "HTTP Fail");
        return err;
    }

    // 检查状态
    if (!strstr(buf, "\"status\":\"1\"")) {
        ESP_LOGE(TAG, "API error: %s", buf);
        snprintf(data->city, sizeof(data->city), "API Err");
        return ESP_FAIL;
    }

    // 高德返回 lives 数组，解析 lives[0] 中的字段
    const char *lives = strstr(buf, "\"lives\":[");
    if (!lives) {
        snprintf(data->city, sizeof(data->city), "Parse Err");
        return ESP_FAIL;
    }

    // 城市
    snprintf(data->city, sizeof(data->city), "%s", CITY_EN);

    // 天气描述（晴/多云/雨等）
    json_get_str(lives, "weather", data->weather, sizeof(data->weather));

    // 温度
    float temp = 0;
    if (json_get_float(lives, "temperature", &temp))
        data->temperature = temp;

    // 湿度
    float humi = 0;
    if (json_get_float(lives, "humidity", &humi))
        data->humidity = humi;

    ESP_LOGI(TAG, "%s %s %.1fC %.0f%%",
             data->city, data->weather, data->temperature, data->humidity);
    return ESP_OK;
}
