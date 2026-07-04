/**
 * @file wifi_drv.c
 * @brief WiFi 连接管理实现
 * 
 * 使用 ESP-IDF 事件驱动模型：
 *   1. wifi_drv_init() → 创建 netif, 注册事件, 发起连接
 *   2. 系统自动处理 WiFi 扫描、认证、DHCP
 *   3. wifi_drv_wait_connected() → 通过信号量等待 IP
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "wifi_drv.h"

static const char *TAG = "wifi_drv";

static EventGroupHandle_t s_event_group;     /**< 事件组，用于同步连接状态 */
static bool s_connected = false;             /**< 当前连接状态 */

/* 事件组 bit 定义 */
#define WIFI_CONNECTED_BIT  BIT0
#define WIFI_FAIL_BIT       BIT1

/* 最大重试次数 */
#define MAX_RETRY       3

/**
 * @brief WiFi 事件处理回调
 * 
 * 处理连接成功/断开和 IP 获取事件，
 * 通过事件组信号量通知等待的任务。
 */
static void event_handler(void *arg, esp_event_base_t event_base,
                          int32_t event_id, void *event_data)
{
    static int retry_count = 0;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        // WiFi 初始化完成，开始连接
        esp_wifi_connect();

    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        // 连接断开或失败，重试
        s_connected = false;
        if (retry_count < MAX_RETRY) {
            retry_count++;
            ESP_LOGW(TAG, "Connection failed, retry %d/%d", retry_count, MAX_RETRY);
            esp_wifi_connect();
        } else {
            // 重试耗尽，通知失败
            xEventGroupSetBits(s_event_group, WIFI_FAIL_BIT);
        }

    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        // 成功获取 IP，连接完成
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Connected! IP: " IPSTR, IP2STR(&event->ip_info.ip));
        retry_count = 0;
        s_connected = true;
        xEventGroupSetBits(s_event_group, WIFI_CONNECTED_BIT);
    }
}

void wifi_drv_init(void)
{
    // 初始化 NVS（WiFi 配置需要）
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 创建事件组
    s_event_group = xEventGroupCreate();

    // 初始化网络接口
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    // 初始化 WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // 注册事件处理
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                    ESP_EVENT_ANY_ID, &event_handler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                    IP_EVENT_STA_GOT_IP, &event_handler, NULL, &instance_got_ip));

    // 配置 WiFi 工作站模式
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASSWORD,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "WiFi init done, connecting to \"%s\"...", WIFI_SSID);
}

bool wifi_drv_wait_connected(void)
{
    // 等待连接成功或失败（pdMS_TO_TICKS 内无法指定 OR，用 portMAX_DELAY 加位检测）
    EventBits_t bits = xEventGroupWaitBits(s_event_group,
                        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                        pdTRUE, pdFALSE, pdMS_TO_TICKS(15000));

    if (bits & WIFI_CONNECTED_BIT) {
        return true;
    } else {
        ESP_LOGE(TAG, "WiFi connection timeout or failed");
        return false;
    }
}

bool wifi_drv_is_connected(void)
{
    return s_connected;
}
