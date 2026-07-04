/**
 * @file weather.h
 * @brief 天气数据获取 — 使用高德地图 API 获取温湿度
 *
 * 使用高德地图 Web 服务 API（需免费注册 Key）：
 *   https://lbs.amap.com → 应用管理 → 创建应用 → 获取 Key
 *
 * 修改城市：改下面 CITY_ZH 宏即可（中文城市名）
 */

#ifndef WEATHER_H
#define WEATHER_H

#include "esp_err.h"

/** ===== 高德地图配置 ===== */
#define AMAP_API_KEY    "YOUR_KEY_HERE"     // ← 把你的 Key 填在这里
#define CITY_ZH         "汕尾"               // 城市中文名（用于查天气）
#define CITY_EN         "Shanwei"            // 城市英文名（显示在 OLED）

/** 天气数据结构 */
typedef struct {
    char city[32];      /**< 城市名称 */
    char weather[16];   /**< 天气描述（晴/多云/雨...） */
    float temperature;  /**< 温度（摄氏度） */
    float humidity;     /**< 相对湿度（%） */
} weather_data_t;

/**
 * @brief 获取天气数据（阻塞，约 1-2 秒）
 *
 * 调用高德地图天气 API，返回实况天气。
 *
 * @param[out] data  天气数据输出
 * @return ESP_OK    成功
 * @return 其他      失败（网络/Key错误等）
 */
esp_err_t weather_fetch(weather_data_t *data);

#endif // WEATHER_H
