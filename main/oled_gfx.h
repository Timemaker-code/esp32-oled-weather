/**
 * @file oled_gfx.h
 * @brief 图形库 — 在 OLED framebuffer 上绘图
 * 
 * 所有函数直接操作 oled_fb[]，调用后需手动 oled_flush() 刷新屏幕。
 * 坐标范围：x ∈ [0,127], y ∈ [0,63]
 */

#ifndef OLED_GFX_H
#define OLED_GFX_H

#include <stdint.h>

/** 设置单个像素 */
void oled_pixel(int x, int y, int on);

/** 填充矩形区域 */
void oled_fill(int x, int y, int w, int h, int fill);

/** 绘制矩形边框 */
void oled_frame(int x, int y, int w, int h);

/** 绘制水平线 */
void oled_hline(int x, int y, int len);

/** 绘制竖直线 */
void oled_vline(int x, int y, int len);

/** 显示 ASCII 字符串（6x8 字体） */
void oled_text(int x, int y, const char *str);

/** 显示单个字符 */
void oled_char(int x, int y, char c);

#endif // OLED_GFX_H
