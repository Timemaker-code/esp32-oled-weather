# ESP32-C3 OLED 天气站

基于 ESP32-C3 + SSD1306 OLED 的 Wi-Fi 天气站。

## 功能

- 连接 Wi-Fi 自动获取天气
- OLED 显示：城市、温度、湿度、天气描述
- 三种页面循环：设备信息 → 天气 → 状态
- 基于高德地图 API，每小时自动刷新

## 硬件连接

| OLED 引脚 | ESP32-C3 |
|-----------|----------|
| SCL       | GPIO8    |
| SDA       | GPIO9    |
| VCC       | 3.3V     |
| GND       | GND      |

## 使用前配置

### 1. Wi-Fi

编辑 `main/wifi_drv.h`，修改 WIFI_SSID 和 WIFI_PASSWORD。

### 2. 高德地图 API Key

编辑 `main/weather.h`，将 `AMAP_API_KEY` 替换为你的 Key。
可前往 https://lbs.amap.com 免费申请。

### 3. 城市

编辑 `main/weather.h`，修改 `CITY_ZH`（城市中文名）和 `CITY_EN`（OLED 显示用）。

## 编译烧录

```bash
idf.py set-target esp32c3
idf.py build
idf.py -p COM7 flash
idf.py -p COM7 monitor
```

## 项目结构

```
project/main/
├── main.c           # 主程序 + UI 页面
├── i2c_drv.c/.h    # I2C 驱动
├── oled_drv.c/.h   # OLED 驱动
├── oled_gfx.c/.h   # 图形库
├── wifi_drv.c/.h   # Wi-Fi 连接
├── weather.c/.h    # 天气获取（高德 API）
└── font.h           # 6x8 字库
```
