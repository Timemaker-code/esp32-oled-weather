/**
 * @file oled_drv.c
 * @brief SSD1306 OLED 驱动实现
 * 
 * 初始化序列说明：
 *   - 0xAE / 0xAF : 显示开关
 *   - 0x8D 0x14   : 开启电荷泵（SSD1306 必须）
 *   - 0x20 0x00   : 水平寻址模式
 *   - 0xA1 / 0xC8 : 段/COM 重映射（默认镜像）
 *   - 0x81 0xCF   : 对比度
 */

#include <string.h>
#include "oled_drv.h"
#include "i2c_drv.h"
#include "driver/i2c_master.h"
#include "esp_log.h"

static const char *TAG = "oled_drv";

static i2c_master_dev_handle_t s_dev = NULL;  /**< OLED I2C 设备句柄 */

/**
 * OLED framebuffer (1024 字节)
 * 每个 bit 对应一个像素: fb[page * 128 + col] 的第 bit 位
 * page = y / 8, bit = y % 8
 */
uint8_t oled_fb[OLED_FB_SIZE];

/**
 * @brief 初始化 SSD1306 OLED
 * 
 * 步骤：
 *   1. 获取 I2C 总线句柄（如未初始化则自动初始化）
 *   2. 在 I2C 总线上添加 OLED 设备（地址 0x3C）
 *   3. 发送完整初始化序列
 *   4. 清屏并刷新
 */
void oled_init(void)
{
    i2c_master_bus_handle_t bus = i2c_drv_init();

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x3C,
        .scl_speed_hz = I2C_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &dev_cfg, &s_dev));

    // 关闭显示 → 配置参数 → 开启显示
    i2c_tx_cmd(s_dev, 0xAE);
    i2c_tx_cmd(s_dev, 0xD5); i2c_tx_cmd(s_dev, 0x80);  // 时钟分频
    i2c_tx_cmd(s_dev, 0xA8); i2c_tx_cmd(s_dev, 0x3F);  // 64 行复用
    i2c_tx_cmd(s_dev, 0xD3); i2c_tx_cmd(s_dev, 0x00);  // 偏移 0
    i2c_tx_cmd(s_dev, 0x40);                             // 起始行 0
    i2c_tx_cmd(s_dev, 0x8D); i2c_tx_cmd(s_dev, 0x14);  // 电荷泵
    i2c_tx_cmd(s_dev, 0x20); i2c_tx_cmd(s_dev, 0x00);  // 水平寻址
    i2c_tx_cmd(s_dev, 0xA1);                             // 段重映射（镜像 X）
    i2c_tx_cmd(s_dev, 0xC8);                             // COM 重映射（镜像 Y）
    i2c_tx_cmd(s_dev, 0xDA); i2c_tx_cmd(s_dev, 0x12);  // COM 引脚
    i2c_tx_cmd(s_dev, 0x81); i2c_tx_cmd(s_dev, 0xCF);  // 对比度
    i2c_tx_cmd(s_dev, 0xD9); i2c_tx_cmd(s_dev, 0xF1);  // 预充电
    i2c_tx_cmd(s_dev, 0xDB); i2c_tx_cmd(s_dev, 0x40);  // VCOMH
    i2c_tx_cmd(s_dev, 0xA4);                             // 显示 RAM 内容
    i2c_tx_cmd(s_dev, 0xA6);                             // 正常显示
    i2c_tx_cmd(s_dev, 0xAF);                             // 显示开

    oled_clear();
    oled_flush();

    ESP_LOGI(TAG, "SSD1306 initialized");
}

/**
 * @brief 将 framebuffer 刷新到 OLED 屏幕
 * 
 * 步骤：
 *   1. 设置列范围 0-127 (命令 0x21)
 *   2. 设置页范围 0-7 (命令 0x22)
 *   3. 一次性发送全部 1024 字节 framebuffer 数据
 */
void oled_flush(void)
{
    i2c_tx_cmd(s_dev, 0x21); i2c_tx_cmd(s_dev, 0x00); i2c_tx_cmd(s_dev, 0x7F);
    i2c_tx_cmd(s_dev, 0x22); i2c_tx_cmd(s_dev, 0x00); i2c_tx_cmd(s_dev, 0x07);
    i2c_tx_data(s_dev, oled_fb, OLED_FB_SIZE);
}

/**
 * @brief 清空 framebuffer（所有像素置 0）
 * 
 * 只清内存，不改 OLED 寄存器。
 * 调用后需执行 oled_flush() 才能看到效果。
 */
void oled_clear(void)
{
    memset(oled_fb, 0, OLED_FB_SIZE);
}
