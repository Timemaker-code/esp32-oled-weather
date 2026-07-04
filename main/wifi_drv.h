/**
 * @file wifi_drv.h
 * @brief WiFi 连接管理 — 初始化、连接、等待联网
 */

#ifndef WIFI_DRV_H
#define WIFI_DRV_H

#include <stdbool.h>

/** WiFi 配置（按需修改） */
#define WIFI_SSID     "MERCURY_4B3C"
#define WIFI_PASSWORD "cjh13169900872"

/**
 * @brief 初始化 WiFi 并开始连接
 * 
 * 自动创建默认事件循环和 WiFi 工作站，设置 SSID/密码后开始连接。
 * 非阻塞，连接状态通过 wifi_drv_wait_connected() 等待。
 */
void wifi_drv_init(void);

/**
 * @brief 阻塞等待 WiFi 连接成功（获取到 IP）
 * 
 * 内部使用 FreeRTOS 信号量，连接成功后立即返回。
 * 超时时间约 10 秒，超时或失败返回 false。
 * 
 * @return true  连接成功
 * @return false 连接失败或超时
 */
bool wifi_drv_wait_connected(void);

/** @brief 查询当前 WiFi 连接状态 */
bool wifi_drv_is_connected(void);

#endif // WIFI_DRV_H
