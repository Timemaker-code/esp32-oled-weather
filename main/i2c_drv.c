/**
 * @file i2c_drv.c
 * @brief I2C 底层驱动实现
 */

#include <stdlib.h>
#include <string.h>
#include "i2c_drv.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "i2c_drv";
static i2c_master_bus_handle_t s_bus = NULL;  /**< 总线句柄（全局唯一，防止重复初始化） */

/**
 * @brief 初始化 I2C 主机总线
 * 
 * 配置 SCL/SDA 引脚、启用内部上拉、创建 I2C 总线实例。
 * 多次调用只初始化一次，后续返回已有句柄。
 * 
 * @return i2c_master_bus_handle_t  总线句柄，可用于添加更多 I2C 设备
 */
i2c_master_bus_handle_t i2c_drv_init(void)
{
    if (s_bus) {
        ESP_LOGW(TAG, "I2C already initialized, returning existing handle");
        return s_bus;
    }

    gpio_set_pull_mode(I2C_SCL_IO, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(I2C_SDA_IO, GPIO_PULLUP_ONLY);

    i2c_master_bus_config_t bus_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = 0,
        .sda_io_num = I2C_SDA_IO,
        .scl_io_num = I2C_SCL_IO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &s_bus));
    ESP_LOGI(TAG, "I2C init OK (SCL=%d, SDA=%d, %dHz)", I2C_SCL_IO, I2C_SDA_IO, I2C_FREQ_HZ);
    return s_bus;
}

/**
 * @brief 向 I2C 设备发送单字节命令
 * 
 * 发送格式: [0x00, cmd]
 * 0x00 是 SSD1306 的命令前缀（Co=0, D/C#=0）
 * 
 * @param dev  设备句柄
 * @param cmd  命令字节
 */
void i2c_tx_cmd(i2c_master_dev_handle_t dev, uint8_t cmd)
{
    uint8_t buf[2] = {0x00, cmd};
    i2c_master_transmit(dev, buf, 2, pdMS_TO_TICKS(100));
}

/**
 * @brief 向 I2C 设备发送多字节数据
 * 
 * 发送格式: [0x40, data[0], data[1], ..., data[len-1]]
 * 0x40 是 SSD1306 的数据前缀（Co=0, D/C#=1）
 * 所有数据在单个 I2C 事务中发送，避免 STOP 导致列计数器重置
 * 
 * @param dev  设备句柄
 * @param data 数据缓冲区
 * @param len  数据长度
 */
void i2c_tx_data(i2c_master_dev_handle_t dev, const uint8_t *data, size_t len)
{
    uint8_t *buf = malloc(len + 1);
    if (!buf) return;
    buf[0] = 0x40;
    memcpy(buf + 1, data, len);
    i2c_master_transmit(dev, buf, len + 1, pdMS_TO_TICKS(1000));
    free(buf);
}
