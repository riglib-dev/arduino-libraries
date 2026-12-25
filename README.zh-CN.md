# Riglib 洁净室 MIT 嵌入式 C++ 驱动库合集

[English](./README.md) | 简体中文

> [!NOTE]
> **关于本仓库与 Riglib 完整平台的说明**：本仓库仅开源 **38 套 MIT 协议 Arduino API 兼容外设驱动库**，并不代表 Riglib 局限于 Arduino 生态或纯行为级仿真。[**Riglib 在线电路仿真平台**](https://www.riglib.com/)底层运行**自研稀疏 LU SPICE（MNA，默认容差对齐 `ngspice`）模拟求解器**与 **5 大 CPU 架构、31 款指令/寄存器级主板**（AVR、STM32 F1/F4 及 480 MHz STM32H743/RP2040/RP2350/UNO R4/MSPM0/micro:bit ARM Cortex-M、ESP32/S2/S3/ESP8266 Xtensa、ESP32-C/H 与 CH32V RISC-V、STC89C52/STC8H 51 单片机），涵盖 **390+ 物理耦合器件**、**600+ 公开可运行电路作品**、9 台台式仪器（四通道示波器、8 通道 10 协议逻辑分析仪、SG5000 浪涌源、DL3021 电子负载、DP831A 三路电源），且**全部 5 大架构均经过 24 MHz 实板逻辑分析仪对齐校准（25 块物理真板 / 429 项硅片用例）**。详见 [仿真引擎架构与硬件校准白皮书](https://www.riglib.com/docs/simulation-engine-architecture)、[15 大在线仿真专区](https://www.riglib.com/simulators)、[12 份电子交互速查手册](https://www.riglib.com/reference)、[18 款免费在线电子计算器](https://www.riglib.com/tools)，以及配套 27 套单片机实战源码仓 [**`mcu-circuit-examples`**](https://github.com/riglib-dev/mcu-circuit-examples)。

本仓库开源了由 [**Riglib 在线电路仿真平台**](https://www.riglib.com/) 根据芯片官方 Datasheet 与公开协议标准独立编写的 **38 个轻量级、零 GPL/LGPL 传染、MIT 许可的 Arduino API 兼容 C++ 驱动库**（共约 15,587 行 C/C++ 代码）。

所有库均支持 **AVR、STM32、ESP32 全系列、RP2040 / RP2350 与 Arduino Uno R4（RA4M1）**，既可直接编译烧录到**真实硬件开发板**，也可在 [Riglib 浏览器在线电路仿真器](https://www.riglib.com/) 中免安装实时运行。

## 为什么选择洁净室 MIT 驱动库？

- **全量 MIT 宽松许可**：包含对常见 GPL/LGPL 生态库（如 `Keypad`、`Servo`、`LiquidCrystal_I2C`、`OneWire`、`SD (FAT16)`、`IRremote`、`ArduinoJson` 及自带原创 5×7 点阵字库的 `GFX`）的独立 MIT 实现，商业、教学与开源项目均可安心集成。
- **纯 Datasheet 实现、跨架构通用**：不依赖第三方上游源码，无仿真器私有钩子，一套代码可在 8 位 AVR 与 32 位 ARM / Xtensa / RISC-V 主控之间平滑迁移。
- **配套引脚百科与可在线试跑电路**：几乎每个库都配有 Riglib 实测可运行的互动电路作品与元器件引脚图，点击即可在浏览器免登录实时观察波形、串口输出与外设响应。

## 支持架构与平台

| 架构 | 支持板卡 / 平台 |
| --- | --- |
| **AVR（8 位）** | Arduino Uno R3、Nano、Mega 2560、Leonardo、Micro、Pro Mini |
| **ARM Cortex-M** | STM32（Blue Pill F103C8、F103RC、Black Pill F411、F407、480 MHz H743）、Arduino Uno R4 Minima（RA4M1）、Raspberry Pi Pico / Pico 2（RP2040 / RP2350） |
| **Xtensa & RISC-V** | ESP32、ESP32-S2、ESP32-S3、ESP32-C2、ESP32-C3、ESP32-C6、ESP32-H2 |

完整板卡与内置库说明见：[支持开发板列表](https://www.riglib.com/docs/supported-boards) · [内置库说明文档](https://www.riglib.com/docs/built-in-libraries)。

## 全部 38 个开源库目录

### 显示与 LED（7 个）

| 库目录 | 对应芯片 / 协议 | 主头文件 | 引脚图与规格 | 浏览器在线试跑 |
| --- | --- | --- | --- | --- |
| [`adafruit-gfx-library`](./libraries/adafruit-gfx-library/) | 2D 图形绘制核心 + 自研 5×7 点阵字库 | `Adafruit_GFX.h` | [引脚图](https://www.riglib.com/components/display-ssd1306-096) | [ESP32-S3 I2S 音频与 OLED 显示电路](https://www.riglib.com/works/project_8d424bb00a01e2fe868641b6625bc9d7) |
| [`adafruit-ili9341`](./libraries/adafruit-ili9341/) | ILI9341 240×320 SPI 彩色 TFT 屏 | `Adafruit_ILI9341.h` | [引脚图](https://www.riglib.com/components/display-tft-ili9341-240x320) | [ILI9341 触摸 TFT 与 MicroSD 记录仪](https://www.riglib.com/works/project_9a215ac415eb63ca94080849121b7ac6) |
| [`adafruit-neopixel`](./libraries/adafruit-neopixel/) | WS2812B / SK6812 可寻址 RGB/RGBW 灯珠 | `Adafruit_NeoPixel.h` | [引脚图](https://www.riglib.com/components/ws2812b-strip-16) | [WS2812B RGB 灯环与电容触摸氛围灯](https://www.riglib.com/works/project_5bffa276c4246a8d82f17799d559acdf) |
| [`adafruit-ssd1306`](./libraries/adafruit-ssd1306/) | SSD1306 OLED 显示屏（I2C / SPI） | `Adafruit_SSD1306.h` | [引脚图](https://www.riglib.com/components/display-ssd1306-096) | [ESP32-S3 I2S 麦克风与 SSD1306 OLED 监测](https://www.riglib.com/works/project_8d424bb00a01e2fe868641b6625bc9d7) |
| [`fastled`](./libraries/fastled/) | WS2812B / WS2811 RGB/HSV 灯带驱动 | `FastLED.h` | [引脚图](https://www.riglib.com/components/ws2812b-strip-16) | [ESP32-C6 RISC-V 氛围灯带节点](https://www.riglib.com/works/project_1fccb7ab664dd0dd2c79faedd913099c) |
| [`liquidcrystal-i2c`](./libraries/liquidcrystal-i2c/) | HD44780 + PCF8574 I2C 字符液晶（LCD1602/2004） | `LiquidCrystal_I2C.h` | [引脚图](https://www.riglib.com/components/lcd1602-i2c) | [Mega 2560 双舵机与 I2C LCD1602 控制](https://www.riglib.com/works/project_db588afe97b5e6d02d673d18b9323247) |
| [`tm1637`](./libraries/tm1637/) | TM1637 四位数码管驱动 | `TM1637Display.h` | [引脚图](https://www.riglib.com/components/display-tm1637) | [Arduino Nano 超声波测距与 TM1637 显示](https://www.riglib.com/works/project_9f0d3c3958b9efe0443883691dc8d64a) |

### 传感器与测量（12 个）

| 库目录 | 对应芯片 / 协议 | 主头文件 | 引脚图与规格 | 浏览器在线试跑 |
| --- | --- | --- | --- | --- |
| [`adafruit-bme280`](./libraries/adafruit-bme280/) | 博世 BME280 温湿度与气压传感器（I2C） | `Adafruit_BME280.h` | [引脚图](https://www.riglib.com/components/sensor-bme280-i2c) | [ESP32-C3 智能环境监测站（BME280）](https://www.riglib.com/works/project_b9cf208e08d5ecf6a02ea728cda34cde) |
| [`adafruit-ina219`](./libraries/adafruit-ina219/) | TI INA219 高端 I2C 电流电压功率监测芯片 | `Adafruit_INA219.h` | [引脚图](https://www.riglib.com/components/power-monitor-ina219) | [INA219 高端直流电压电流功率表](https://www.riglib.com/works/project_b3854f5079eacba0a5da87271dd02fe7) |
| [`adafruit-mcp3008`](./libraries/adafruit-mcp3008/) | Microchip MCP3008 8 通道 10 位 SPI ADC | `Adafruit_MCP3008.h` | [引脚图](https://www.riglib.com/components/adc-mcp3008-i-p) | [MCP3008 8 通道 SPI ADC 与 NTC 精密测温](https://www.riglib.com/works/project_35167fdadf6a1142c73395aa34aa31e1) |
| [`adafruit-mcp4725`](./libraries/adafruit-mcp4725/) | Microchip MCP4725 12 位 I2C 数模转换器 | `Adafruit_MCP4725.h` | [引脚图](https://www.riglib.com/components/dac-mcp4725a0t-e-ch) | [编码器测速与 MCP4725 12 位 DAC 模拟输出](https://www.riglib.com/works/project_accd333218285b0935d3c69cc567222d) |
| [`adafruit-mlx90614`](./libraries/adafruit-mlx90614/) | Melexis MLX90614 非接触红外测温（SMBus/I2C） | `Adafruit_MLX90614.h` | [引脚图](https://www.riglib.com/components/ir-temp-mlx90614) | [PTC 加热与 MLX90614 红外测温热耦合实验](https://www.riglib.com/works/project_f1137d54f27d0df27430c5843d9ef30e) |
| [`adafruit-tcs34725`](./libraries/adafruit-tcs34725/) | AMS TCS34725 I2C 光学颜色传感器 | `Adafruit_TCS34725.h` | [引脚图](https://www.riglib.com/components/color-sensor-tcs34725) | [RGB 光耦合与 TCS34725 颜色实时识别](https://www.riglib.com/works/project_d298827b2392da8131c0865623db5c0e) |
| [`adafruit-unified-sensor`](./libraries/adafruit-unified-sensor/) | 统一传感器事件结构与基类接口 | `Adafruit_Sensor.h` | [引脚图](https://www.riglib.com/components/sensor-bme280-i2c) | [ESP32-C3 智能环境监测站](https://www.riglib.com/works/project_b9cf208e08d5ecf6a02ea728cda34cde) |
| [`dallastemperature`](./libraries/dallastemperature/) | DS18B20 / DS18S20 1-Wire 数字温度计 | `DallasTemperature.h` | [引脚图](https://www.riglib.com/components/temperature-ds18b20-to92) | [Arduino DS18B20 温度声光报警器](https://www.riglib.com/works/project_19620a02c925d708d7987d2874b112c2) |
| [`dht-sensor-library`](./libraries/dht-sensor-library/) | 奥松 DHT11 / DHT22 单总线温湿度传感器 | `DHT.h` | [引脚图](https://www.riglib.com/components/sensor-dht-module) | [智能水培温室三合一监测（DHT）](https://www.riglib.com/works/project_35602b56bad0317ad095a1e2b3cedc61) |
| [`gy521`](./libraries/gy521/) | InvenSense MPU-6050 六轴陀螺仪加速度计 | `GY521.h` | [引脚图](https://www.riglib.com/components/motion-mpu6050) | [Arduino UNO 经 BSS138 电平转换驱动 MPU6050](https://www.riglib.com/works/project_3cc75640f772aa5c5a50ce8c963c2598) |
| [`hx711`](./libraries/hx711/) | 海芯 HX711 24 位称重传感器专用 ADC | `HX711.h` | [引脚图](https://www.riglib.com/components/loadcell-hx711-module) | [HX711 24 位高精度电子秤](https://www.riglib.com/works/project_1e18a405c6343c24fa5a10c8feaa2366) |
| [`tinygpsplus`](./libraries/tinygpsplus/) | NMEA-0183 GNSS/GPS 语句解析器（NEO-6M） | `TinyGPSPlus.h` | [引脚图](https://www.riglib.com/components/gps-neo-6m) | [ESP32 硬件串口实验：NEO-6M GPS 与 DFPlayer](https://www.riglib.com/works/project_60094212cd557143450509b4d6e1b267) |

### 通信、存储与音频（7 个）

| 库目录 | 对应芯片 / 协议 | 主头文件 | 引脚图与规格 | 浏览器在线试跑 |
| --- | --- | --- | --- | --- |
| [`dfrobot-dfplayer-mini`](./libraries/dfrobot-dfplayer-mini/) | DFPlayer Mini / YX5200-24SS 串口 MP3 播报模块 | `DFRobotDFPlayerMini.h` | [引脚图](https://www.riglib.com/components/audio-dfplayer-mini) | [ESP32 串口实验：GPS 与 DFPlayer 语音播报](https://www.riglib.com/works/project_60094212cd557143450509b4d6e1b267) |
| [`irremote`](./libraries/irremote/) | NEC / NEC2 38 kHz 红外遥控收发库 | `IRremote.hpp` | [引脚图](https://www.riglib.com/components/ir-receiver-module) | [NEC 38 kHz 红外遥控智能家居控制终端](https://www.riglib.com/works/project_77a9a9146d708b3c42421ac45d1a1cec) |
| [`mcp-can`](./libraries/mcp-can/) | Microchip MCP2515 SPI CAN 2.0B 总线控制器 | `mcp_can.h` | [引脚图](https://www.riglib.com/components/can-mcp2515-module) | [双节点 MCP2515 物理 CAN 总线遥测实验](https://www.riglib.com/works/project_dd0d8bfa85e66ffc20900c96a1d3c7a9) |
| [`mfrc522`](./libraries/mfrc522/) | NXP MFRC522 13.56 MHz SPI RFID 读卡器 | `MFRC522.h` | [引脚图](https://www.riglib.com/components/rfid-rc522) | [RC522 13.56 MHz RFID 智能门禁系统](https://www.riglib.com/works/project_0fcccad7ba2fffd9950fc816e79dd36e) |
| [`ntpclient`](./libraries/ntpclient/) | 基于 Arduino UDP 的 RFC 5905 NTP 授时客户端 | `NTPClient.h` | [引脚图](https://www.riglib.com/components/esp32-devkitc-v4-wroom-32e-n4) | [ESP32 Wi-Fi、MQTT 与 WebServer 环境节点](https://www.riglib.com/works/project_0813171d4ffd1da18cca09b53d9759c5) |
| [`onewire`](./libraries/onewire/) | 1-Wire 单总线协议、ROM 搜索与 CRC-8/16 | `OneWire.h` | [引脚图](https://www.riglib.com/components/temperature-ds18b20-to92) | [Arduino DS18B20 1-Wire 温度报警器](https://www.riglib.com/works/project_19620a02c925d708d7987d2874b112c2) |
| [`sd`](./libraries/sd/) | SPI SD v2.0 / SDHC 与 FAT16 文件系统 | `SD.h` | [引脚图](https://www.riglib.com/components/storage-microsd-spi) | [ILI9341 触摸屏与 MicroSD FAT16 日志记录仪](https://www.riglib.com/works/project_9a215ac415eb63ca94080849121b7ac6) |

### 电机、执行器与 GPIO 扩展（3 个）

| 库目录 | 对应芯片 / 协议 | 主头文件 | 引脚图与规格 | 浏览器在线试跑 |
| --- | --- | --- | --- | --- |
| [`accelstepper`](./libraries/accelstepper/) | 梯形加减速步进电机规划器（A4988 / 四线步进） | `AccelStepper.h` | [引脚图](https://www.riglib.com/components/stepper-nema17-a4988) | [NEMA17 步进电机与 A4988 细分驱动实验](https://www.riglib.com/works/project_1081e32476ee0c57c7e31c4d39db9add) |
| [`adafruit-mcp23017-arduino-library`](./libraries/adafruit-mcp23017-arduino-library/) | Microchip MCP23017 / MCP23008 I2C 16 位 IO 扩展 | `Adafruit_MCP23X17.h` | [引脚图](https://www.riglib.com/components/io-mcp23017-e-sp) | [MCP23017 16 位 I2C GPIO 扩展与时钟电路](https://www.riglib.com/works/project_b8558334a372bc87a43046e04c6aa385) |
| [`servo`](./libraries/servo/) | 50 Hz 舵机控制库（MIT 洁净室实现） | `Servo.h` | [引脚图](https://www.riglib.com/components/servo) | [Arduino Mega 2560 双舵机与 RGB 调光](https://www.riglib.com/works/project_db588afe97b5e6d02d673d18b9323247) |

### 输入、触摸与 USB HID（6 个）

| 库目录 | 对应芯片 / 协议 | 主头文件 | 引脚图与规格 | 浏览器在线试跑 |
| --- | --- | --- | --- | --- |
| [`adafruit-mpr121`](./libraries/adafruit-mpr121/) | NXP MPR121 12 通道 I2C 电容触摸控制器 | `Adafruit_MPR121.h` | [引脚图](https://www.riglib.com/components/touch-mpr121-12ch) | [MPR121 12 通道电容触摸钢琴](https://www.riglib.com/works/project_9de03cb8c08795676743496343ae4bba) |
| [`encoder`](./libraries/encoder/) | 正交旋转编码器解码库（KY-040 / 电机编码器） | `Encoder.h` | [引脚图](https://www.riglib.com/components/rotary-encoder-ky040) | [ESP32 正交旋转编码器计数实验](https://www.riglib.com/works/project_2c57781ef3a6d65cacfdd7f1bd60e6d0) |
| [`keyboard`](./libraries/keyboard/) | USB HID 键盘协议库（Leonardo / 原生 USB） | `Keyboard.h` | [引脚图](https://www.riglib.com/components/arduino-leonardo) | [Arduino Leonardo 原生 USB HID](https://www.riglib.com/components/arduino-leonardo) |
| [`keypad`](./libraries/keypad/) | 矩阵键盘扫描库（零 GPL 传染 MIT 替代实现） | `Keypad.h` | [引脚图](https://www.riglib.com/components/keypad-membrane-matrix-4x4) | [Arduino Mega 2560 4×4 矩阵键盘电子密码锁](https://www.riglib.com/works/project_40d60e007356f71c91263929e94d5be9) |
| [`mouse`](./libraries/mouse/) | USB HID 鼠标协议库（Leonardo / 原生 USB） | `Mouse.h` | [引脚图](https://www.riglib.com/components/arduino-leonardo) | [Arduino Leonardo 原生 USB HID](https://www.riglib.com/components/arduino-leonardo) |
| [`xpt2046-touchscreen`](./libraries/xpt2046-touchscreen/) | XPT2046 四线电阻触摸屏 SPI 控制器 | `XPT2046_Touchscreen.h` | [引脚图](https://www.riglib.com/components/display-tft-ili9341-240x320) | [ILI9341 触摸 TFT 与 MicroSD 数据记录仪](https://www.riglib.com/works/project_9a215ac415eb63ca94080849121b7ac6) |

### 通用总线、时钟与数据工具（3 个）

| 库目录 | 对应芯片 / 协议 | 主头文件 | 引脚图与规格 | 浏览器在线试跑 |
| --- | --- | --- | --- | --- |
| [`adafruit-busio`](./libraries/adafruit-busio/) | I2C / SPI / 寄存器通用总线抽象层 | `Adafruit_BusIO_Register.h` | [引脚图](https://www.riglib.com/components/sensor-bme280-i2c) | [ESP32-C3 I2C 传感器与 OLED 环境监测节点](https://www.riglib.com/works/project_b9cf208e08d5ecf6a02ea728cda34cde) |
| [`arduinojson`](./libraries/arduinojson/) | RFC 8259 JSON 解析、DOM 与序列化库 | `ArduinoJson.h` | [引脚图](https://www.riglib.com/components/esp32-devkitc-v4-wroom-32e-n4) | [ESP32 Wi-Fi、MQTT 与 JSON 遥测节点](https://www.riglib.com/works/project_0813171d4ffd1da18cca09b53d9759c5) |
| [`rtclib`](./libraries/rtclib/) | DS1307 / DS3231 实时时钟与 DateTime 工具 | `RTClib.h` | [引脚图](https://www.riglib.com/components/rtc-ds1307) | [DS1307 实时时钟日历与纽扣电池掉电保持](https://www.riglib.com/works/project_08fd5e6013d8661fc1929858e338eb2f) |

## 安装与使用

### Arduino IDE
1. 克隆或下载本仓库。
2. 将 `libraries/<库目录>/` 复制到本机 Arduino 库目录（如 `~/Documents/Arduino/libraries/`），或将单个子目录打包为 `.zip` 后通过 **项目 → 加载库 → 添加 .ZIP 库...** 导入。
3. 若某个库依赖基础库（例如 `adafruit-ssd1306` 依赖 `adafruit-gfx-library` 与 `adafruit-busio`），请一并复制对应目录。

### PlatformIO
在 `platformio.ini` 中添加：

```ini
[env:uno]
platform = atmelavr
board = uno
framework = arduino
lib_extra_dirs = path/to/arduino-libraries/libraries
```

### 浏览器零安装在线仿真
上述 38 个库均已预装在 [**Riglib 在线电路仿真器**](https://www.riglib.com/) 中。打开任意 [在线仿真专区](https://www.riglib.com/simulators)、[引脚与协议速查手册](https://www.riglib.com/reference)、[元器件引脚百科](https://www.riglib.com/components) 或 [公开电路作品](https://www.riglib.com/works)，即可在浏览器或 iPad 上直接运行代码与仿真电路。如需完整的 51 / STM32 / ESP32 / Arduino / Pico 实战工程源码与接线图，请同时收藏配套开源仓 [**`riglib-dev/mcu-circuit-examples`**](https://github.com/riglib-dev/mcu-circuit-examples)。

## 洁净室声明与商标说明

- 本仓库全部源码均由 Riglib 参考芯片公开数据手册、应用笔记及国际标准协议（RFC 8259、RFC 5905、NMEA-0183、ISO/IEC 14443-3A、FAT16 等）独立从零编写。
- 文中及头文件名中涉及的 **Arduino**、**Adafruit**、**ArduinoJson**、**FastLED**、**DFRobot**、**Bosch**、**Microchip**、**TI**、**NXP** 等名称均为原权利人商标；保留常用头文件与类名仅用于兼容既有 Arduino 草图 API，不代表任何官方背书或隶属关系。
- 平台自带的第三方 LGPL 核心库（`Wire`、`SPI` 等）与仿真器专用虚拟网络栈均已排除在本仓库之外。

## 开源协议

本仓库全部 38 个库均采用 **MIT License** 开源，详见 [`LICENSE`](./LICENSE)。
