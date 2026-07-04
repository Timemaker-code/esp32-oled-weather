/**
 * @file i2c_drv.h
 * @brief I2C 底层驱动 — 初始化 I2C 总线，提供收发接口
 * 
 * 可复用给其他 I2C 设备（传感器等）。
 * 使用前先调用 i2c_drv_init()，获取总线句柄后可添加更多设备。
 */

#ifndef I2C_DRV_H
#define I2C_DRV_H

#include <stdint.h>
#include <stddef.h>
#include "driver/i2c_master.h"

// I2C 引脚配置（按需修改）
#define I2C_SCL_IO      8
#define I2C_SDA_IO      9
#define I2C_FREQ_HZ     400000

/**
 * @brief 初始化 I2C 主机总线
 * @return i2c_master_bus_handle_t  I2C 总线句柄，供添加其他设备用
 */
i2c_master_bus_handle_t i2c_drv_init(void);

/**
 * @brief 向指定设备发送命令（1 字节，带 0x00 前缀）
 * @param dev   设备句柄
 * @param cmd   命令字节
 */
void i2c_tx_cmd(i2c_master_dev_handle_t dev, uint8_t cmd);

/**
 * @brief 向指定设备发送数据（带 0x40 前缀）
 * @param dev   设备句柄
 * @param data  数据缓冲区
 * @param len   数据长度
 */
void i2c_tx_data(i2c_master_dev_handle_t dev, const uint8_t *data, size_t len);

#endif // I2C_DRV_H
