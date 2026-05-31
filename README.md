# ESP32-S3 Camera WiFi Streamer

ESP32-S3 (WROOM module, no PSRAM) + OV5640 摄像头 + WiFi JPEG 流。

## 硬件

- **MCU**: ESP32-S3 WROOM (无 PSRAM, 8MB Flash)
- **摄像头**: OV5640
- **连接**: 单帧 JPEG (640x480 VGA)

## 接线 (ESP32-S3 SuperMini)

| OV5640 | ESP32-S3 |
|--------|----------|
| XCLK   | GPIO15   |
| SIOD   | GPIO4    |
| SIOC   | GPIO5    |
| D0     | GPIO11   |
| D1     | GPIO9    |
| D2     | GPIO8    |
| D3     | GPIO10   |
| D4     | GPIO12   |
| D5     | GPIO18   |
| D6     | GPIO17   |
| D7     | GPIO16   |
| VSYNC  | GPIO6    |
| HREF   | GPIO7    |
| PCLK   | GPIO13   |
| GND    | GND      |
| 3.3V   | 3.3V     |

> PWDN 和 RESET 未连接 (悬空或 -1)

## WiFi 配置

修改 `main/espcam.c` 第 18-19 行:

```c
#define WIFI_SSID     "你的SSID"
#define WIFI_PASS     "你的密码"
```

### 多 AP 同名问题

附近有多个同名 SSID 时，代码会扫描所有 AP 并自动选择信号最强的连接。

## 构建与烧录

### 环境

- ESP-IDF 5.5
- Python: `D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe`
- 串口: COM4, 波特率 115200

### 构建

```powershell
# PowerShell
D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe D:\espidf\tools\idf.py build
```

### 烧录

```powershell
D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe D:\espidf\components\esptool_py\esptool\esptool.py `
  -p COM4 -b 921600 `
  --before default_reset `
  --after hard_reset `
  write_flash `
  0x1000 build\bootloader\bootloader.bin `
  0x8000 build\partition_table\partitions.bin `
  0x10000 build\espcam.bin
```

### 完整构建+烧录

```powershell
# PowerShell (先清理)
D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe D:\espidf\tools\idf.py fullclean
.\full_build_flash.ps1
```

## 访问

- 单帧: `http://<IP>/cam.jpg`
- MJPEG 流: `http://<IP>/jpgstream`
- HTML 预览: `http://<IP>/`

## sdkconfig 关键配置

```
CONFIG_SPIRAM=n           # ESP32-S3 WROOM 无 PSRAM
CONFIG_ESP32S3_SPIRAM_SUPPORT=n
CONFIG_ESPTOOLPY_BAUD_921600B=y
CONFIG_ESPTOOLPY_PORT="COM4"
```

## 项目结构

```
esp32s3_cam_260531/
├── main/
│   ├── espcam.c         # 主程序 (WiFi + 摄像头 + HTTP)
│   └── camera_pins.h    # 引脚定义
├── components/
│   └── esp32-camera/    # esp32-camera 组件
├── build/               # 构建输出
├── full_build_flash.ps1 # 清理+构建+烧录脚本
├── flash_only.ps1       # 仅烧录脚本
└── sdkconfig           # ESP-IDF 配置
```

## 解决过的问题

1. **无 PSRAM**: `CAMERA_FB_IN_DRAM` + `fb_count=1` + `FRAMESIZE_VGA`
2. **多同名 AP**: 扫描后选择 RSSI 最强的 AP
3. **WiFi 认证**: 强制 `WIFI_AUTH_WPA2_PSK` 避免 8 字符密码被误判
4. **PSRAM 崩溃**: sdkconfig 关闭所有 SPIRAM 相关选项
