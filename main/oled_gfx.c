/**
 * @file oled_gfx.c
 * @brief 图形库实现
 * 
 * 操作 oled_fb[] 的像素映射关系：
 *   page = y / 8,  bit = y % 8
 *   fb[page * 128 + x] 的第 bit 位对应像素 (x, y)
 */

#include "oled_gfx.h"
#include "oled_drv.h"
#include "font.h"

/**
 * @brief 设置单个像素
 * 
 * 坐标超出屏幕范围 (0-127, 0-63) 时自动忽略。
 * 
 * @param x   列坐标 (0-127)
 * @param y   行坐标 (0-63)
 * @param on  1=点亮, 0=熄灭
 */
void oled_pixel(int x, int y, int on)
{
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) return;
    int page = y / 8;
    int bit  = y % 8;
    int idx  = page * OLED_WIDTH + x;
    if (on) oled_fb[idx] |=  (1 << bit);
    else    oled_fb[idx] &= ~(1 << bit);
}

/**
 * @brief 填充矩形区域
 * 
 * @param x,y   左上角坐标
 * @param w,h   宽度和高度
 * @param fill  1=白色填充, 0=黑色填充
 */
void oled_fill(int x, int y, int w, int h, int fill)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            oled_pixel(x + i, y + j, fill);
}

/**
 * @brief 绘制矩形边框（4 条边）
 * 
 * @param x,y   左上角坐标
 * @param w,h   宽度和高度
 */
void oled_frame(int x, int y, int w, int h)
{
    oled_fill(x, y, w, 1, 1);       // 上边
    oled_fill(x, y + h - 1, w, 1, 1);  // 下边
    oled_fill(x, y, 1, h, 1);       // 左边
    oled_fill(x + w - 1, y, 1, h, 1);  // 右边
}

/** @brief 绘制水平线（从 (x,y) 向右 len 个像素） */
void oled_hline(int x, int y, int len)   { oled_fill(x, y, len, 1, 1); }

/** @brief 绘制竖直线（从 (x,y) 向下 len 个像素） */
void oled_vline(int x, int y, int len)   { oled_fill(x, y, 1, len, 1); }

/**
 * @brief 在指定位置显示一个 ASCII 字符
 * 
 * 使用 6x8 点阵字库，支持 ASCII 0x20-0x7E。
 * 不支持中文，不支持换行。
 * 
 * @param x,y  字符左上角坐标
 * @param c    要显示的字符
 */
void oled_char(int x, int y, char c)
{
    if (c < 0x20 || c > 0x7E) c = ' ';
    int idx = (c - 0x20) * 6;
    for (int col = 0; col < 6; col++) {
        uint8_t line = font6x8[idx + col];
        for (int row = 0; row < 8; row++) {
            oled_pixel(x + col, y + row, (line >> row) & 1);
        }
    }
}

/**
 * @brief 显示 ASCII 字符串
 * 
 * 字符间距 6 像素（字宽 6），不自动换行。
 * 如需换行，手动计算 y 坐标 + 10。
 * 
 * @param x,y  字符串左上角坐标
 * @param str  要显示的字符串（以 '\0' 结束）
 */
void oled_text(int x, int y, const char *str)
{
    while (*str) {
        oled_char(x, y, *str);
        x += 6;
        str++;
    }
}
