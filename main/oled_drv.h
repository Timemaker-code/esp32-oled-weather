/**
 * @file oled_drv.h
 * @brief SSD1306 OLED 驱动 — 初始化、清屏、刷新 framebuffer
 * 
 * 依赖 i2c_drv 提供 I2C 通信。
 * framebuffer oled_fb[] 定义在此模块，绘图库通过此指针操作像素。
 */

#ifndef OLED_DRV_H
#define OLED_DRV_H

#include <stdint.h>

#define OLED_WIDTH      128
#define OLED_HEIGHT     64
#define OLED_FB_SIZE    (OLED_WIDTH * OLED_HEIGHT / 8)  // 1024 字节

/** OLED framebuffer，绘图库直接操作此缓冲区 */
extern uint8_t oled_fb[OLED_FB_SIZE];

/**
 * @brief 初始化 OLED 并发送完整初始化序列
 *        必须在 I2C 初始化之后调用
 */
void oled_init(void);

/**
 * @brief 将 framebuffer 内容刷新到 OLED 屏幕
 *        使用列/页范围命令 + 单次 I2C 事务发送全部数据
 */
void oled_flush(void);

/**
 * @brief 清空 framebuffer（全部置 0）
 */
void oled_clear(void);

#endif // OLED_DRV_H
