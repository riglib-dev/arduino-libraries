# Riglib Clean-Room Embedded C++ Libraries (MIT)

English | [简体中文](./README.zh-CN.md)

> [!NOTE]
> **About This Repository vs. the Full Riglib Platform**: This repository contains only our **38 open-source MIT Arduino-API C++ peripheral driver libraries**. The [**Riglib Online Circuit Simulator**](https://www.riglib.com/en) itself is a full **mixed-signal SPICE (sparse-LU MNA aligned with `ngspice` defaults) + multi-architecture register-level MCU platform** supporting **31 boards across 5 CPU architectures** (AVR, STM32 F1/F4 & 480 MHz STM32H743 / RP2040 / RP2350 / RA4M1 / MSPM0 / micro:bit ARM Cortex-M, ESP32/S2/S3/ESP8266 Xtensa, ESP32-C/H & WCH CH32V RISC-V, and 8051/STC8H), **390+ components**, **600+ live public circuits**, 9 bench instruments (4-channel oscilloscope, 8-channel 10-protocol logic analyzer, SG5000 surge source, DL3021 electronic load, DP831A triple supply), and **cross-architecture 24 MHz real-silicon calibration across 25 physical boards / 429 cases**. Read the [Engine Architecture & Hardware Calibration Whitepaper](https://www.riglib.com/en/docs/simulation-engine-architecture), browse our [15 Online Simulators](https://www.riglib.com/en/simulators), [12 Interactive Pinout & Reference Guides](https://www.riglib.com/en/reference), [18 Free Electronics Calculators](https://www.riglib.com/en/tools), or check out our companion [**`mcu-circuit-examples`**](https://github.com/riglib-dev/mcu-circuit-examples) repository (27 ready-to-run 8051/STM32/ESP32/Arduino/Pico projects).
>
> **中文说明**：本仓库开源 38 套零 GPL/LGPL 传染的 MIT 嵌入式 C++ 驱动库，支持 Arduino / STM32 / ESP32 / Pico / UNO R4 真板编译与 [Riglib 浏览器免安装在线电路仿真](https://www.riglib.com/)。👉 查看完整中文目录：[**README.zh-CN.md**](./README.zh-CN.md) · 配套 27 套单片机实战电路源码仓：[**`mcu-circuit-examples`**](https://github.com/riglib-dev/mcu-circuit-examples)。

A collection of **38 lightweight, clean-room MIT-licensed Arduino-API-compatible C++ libraries** (~15,587 lines of C/C++), written independently from official chip datasheets and protocol specifications by [**Riglib**](https://www.riglib.com/en).

Every library compiles cleanly across **AVR, STM32, ESP32, RP2040 / RP2350, and Renesas RA4M1**, runs on **both physical hardware and the [Riglib Online Circuit Simulator](https://www.riglib.com/en)**, and carries **zero GPL / LGPL copyleft obligations**.

## Why Clean-Room MIT Libraries?

- **Permissive MIT License Everywhere**: Drop-in compatible MIT alternatives even for ecosystems where traditional community libraries are GPL/LGPL (such as `Keypad`, `Servo`, `LiquidCrystal_I2C`, `OneWire`, `SD`, `IRremote`, `ArduinoJson`, and `GFX` with an original 5×7 dot-matrix ASCII font).
- **Datasheet-Derived & Portable**: Written from scratch against official IC register maps and timing diagrams—no vendor-specific lock-in, works across 8-bit AVR and 32-bit ARM / Xtensa / RISC-V boards.
- **Verified on Real Circuits in Browser**: Nearly every library in this repository is paired with an interactive circuit simulation you can run immediately in your browser with zero login at [riglib.com](https://www.riglib.com/en/works).

## Supported Architectures & Platforms

| Architecture | Platforms / Boards |
| --- | --- |
| **AVR (8-bit)** | Arduino Uno R3, Nano, Mega 2560, Leonardo, Micro, Pro Mini |
| **ARM Cortex-M** | STM32 (Blue Pill F103C8, F103RC, Black Pill F411, F407, 480 MHz H743), Arduino Uno R4 Minima (RA4M1), Raspberry Pi Pico / Pico 2 (RP2040 / RP2350) |
| **Xtensa & RISC-V** | ESP32, ESP32-S2, ESP32-S3, ESP32-C2, ESP32-C3, ESP32-C6, ESP32-H2 |

See the full board compatibility guide on Riglib: [Supported Boards](https://www.riglib.com/en/docs/supported-boards) · [Built-in Libraries Docs](https://www.riglib.com/en/docs/built-in-libraries).

## Library Catalog (38 Libraries)

### Displays & LEDs (7)

| Library | Target Chip / Protocol | Primary Header | Pinout & Specs | Try Live in Browser |
| --- | --- | --- | --- | --- |
| [`adafruit-gfx-library`](./libraries/adafruit-gfx-library/) | 2D Graphics Core + 5×7 Font | `Adafruit_GFX.h` | [Pinout](https://www.riglib.com/en/components/display-ssd1306-096) | [ESP32-S3 I2S Audio & OLED Display](https://www.riglib.com/en/works/project_8d424bb00a01e2fe868641b6625bc9d7) |
| [`adafruit-ili9341`](./libraries/adafruit-ili9341/) | ILI9341 240×320 SPI Color TFT | `Adafruit_ILI9341.h` | [Pinout](https://www.riglib.com/en/components/display-tft-ili9341-240x320) | [ILI9341 240×320 Touch TFT & MicroSD Logger](https://www.riglib.com/en/works/project_9a215ac415eb63ca94080849121b7ac6) |
| [`adafruit-neopixel`](./libraries/adafruit-neopixel/) | WS2812B / SK6812 Addressable RGB/RGBW LEDs | `Adafruit_NeoPixel.h` | [Pinout](https://www.riglib.com/en/components/ws2812b-strip-16) | [WS2812B RGB Ring & Capacitive Touch Lamp](https://www.riglib.com/en/works/project_5bffa276c4246a8d82f17799d559acdf) |
| [`adafruit-ssd1306`](./libraries/adafruit-ssd1306/) | SSD1306 128×64 / 128×32 OLED (I2C/SPI) | `Adafruit_SSD1306.h` | [Pinout](https://www.riglib.com/en/components/display-ssd1306-096) | [ESP32-S3 I2S Mic & SSD1306 OLED Monitor](https://www.riglib.com/en/works/project_8d424bb00a01e2fe868641b6625bc9d7) |
| [`fastled`](./libraries/fastled/) | WS2812B / WS2811 RGB/HSV LED Strips | `FastLED.h` | [Pinout](https://www.riglib.com/en/components/ws2812b-strip-16) | [ESP32-C6 RISC-V Ambient Light Strip Node](https://www.riglib.com/en/works/project_1fccb7ab664dd0dd2c79faedd913099c) |
| [`liquidcrystal-i2c`](./libraries/liquidcrystal-i2c/) | HD44780 + PCF8574 I2C Character LCD | `LiquidCrystal_I2C.h` | [Pinout](https://www.riglib.com/en/components/lcd1602-i2c) | [Mega 2560 Dual-Servo & I2C LCD1602 Controller](https://www.riglib.com/en/works/project_db588afe97b5e6d02d673d18b9323247) |
| [`tm1637`](./libraries/tm1637/) | TM1637 4-Digit 7-Segment LED Display | `TM1637Display.h` | [Pinout](https://www.riglib.com/en/components/display-tm1637) | [Arduino Nano Ultrasonic Alarm with TM1637](https://www.riglib.com/en/works/project_9f0d3c3958b9efe0443883691dc8d64a) |

### Sensors & Measurement (12)

| Library | Target Chip / Protocol | Primary Header | Pinout & Specs | Try Live in Browser |
| --- | --- | --- | --- | --- |
| [`adafruit-bme280`](./libraries/adafruit-bme280/) | Bosch BME280 Temp / Pressure / Humidity (I2C) | `Adafruit_BME280.h` | [Pinout](https://www.riglib.com/en/components/sensor-bme280-i2c) | [ESP32-C3 Smart Environment Monitor (BME280)](https://www.riglib.com/en/works/project_b9cf208e08d5ecf6a02ea728cda34cde) |
| [`adafruit-ina219`](./libraries/adafruit-ina219/) | TI INA219 High-Side I2C Current & Power Monitor | `Adafruit_INA219.h` | [Pinout](https://www.riglib.com/en/components/power-monitor-ina219) | [INA219 High-Side DC Voltage/Current/Power Meter](https://www.riglib.com/en/works/project_b3854f5079eacba0a5da87271dd02fe7) |
| [`adafruit-mcp3008`](./libraries/adafruit-mcp3008/) | Microchip MCP3008 8-Ch 10-Bit SPI ADC | `Adafruit_MCP3008.h` | [Pinout](https://www.riglib.com/en/components/adc-mcp3008-i-p) | [MCP3008 8-Channel SPI ADC & NTC Thermometer](https://www.riglib.com/en/works/project_35167fdadf6a1142c73395aa34aa31e1) |
| [`adafruit-mcp4725`](./libraries/adafruit-mcp4725/) | Microchip MCP4725 12-Bit I2C DAC | `Adafruit_MCP4725.h` | [Pinout](https://www.riglib.com/en/components/dac-mcp4725a0t-e-ch) | [Encoder Tachometer & MCP4725 12-Bit DAC Output](https://www.riglib.com/en/works/project_accd333218285b0935d3c69cc567222d) |
| [`adafruit-mlx90614`](./libraries/adafruit-mlx90614/) | Melexis MLX90614 Non-Contact IR Thermometer | `Adafruit_MLX90614.h` | [Pinout](https://www.riglib.com/en/components/ir-temp-mlx90614) | [Thermal Coupling Lab with MLX90614 IR Sensor](https://www.riglib.com/en/works/project_f1137d54f27d0df27430c5843d9ef30e) |
| [`adafruit-tcs34725`](./libraries/adafruit-tcs34725/) | AMS TCS34725 RGBC Optical Color Sensor | `Adafruit_TCS34725.h` | [Pinout](https://www.riglib.com/en/components/color-sensor-tcs34725) | [RGB Optical Coupling & TCS34725 Color Meter](https://www.riglib.com/en/works/project_d298827b2392da8131c0865623db5c0e) |
| [`adafruit-unified-sensor`](./libraries/adafruit-unified-sensor/) | Unified Sensor Event Types & Base Class | `Adafruit_Sensor.h` | [Pinout](https://www.riglib.com/en/components/sensor-bme280-i2c) | [ESP32-C3 Smart Environment Monitor](https://www.riglib.com/en/works/project_b9cf208e08d5ecf6a02ea728cda34cde) |
| [`dallastemperature`](./libraries/dallastemperature/) | DS18B20 / DS18S20 / DS1822 1-Wire Thermometer | `DallasTemperature.h` | [Pinout](https://www.riglib.com/en/components/temperature-ds18b20-to92) | [Arduino DS18B20 Temperature Alarm](https://www.riglib.com/en/works/project_19620a02c925d708d7987d2874b112c2) |
| [`dht-sensor-library`](./libraries/dht-sensor-library/) | Aosong DHT11 / DHT22 Single-Wire Sensor | `DHT.h` | [Pinout](https://www.riglib.com/en/components/sensor-dht-module) | [Smart Hydroponic Greenhouse Monitor (DHT)](https://www.riglib.com/en/works/project_35602b56bad0317ad095a1e2b3cedc61) |
| [`gy521`](./libraries/gy521/) | InvenSense MPU-6050 6-Axis IMU (I2C) | `GY521.h` | [Pinout](https://www.riglib.com/en/components/motion-mpu6050) | [Arduino UNO to 3.3V MPU6050 via BSS138 Shifter](https://www.riglib.com/en/works/project_3cc75640f772aa5c5a50ce8c963c2598) |
| [`hx711`](./libraries/hx711/) | Avia HX711 24-Bit Load-Cell Bridge ADC | `HX711.h` | [Pinout](https://www.riglib.com/en/components/loadcell-hx711-module) | [HX711 24-Bit Precision Digital Scale](https://www.riglib.com/en/works/project_1e18a405c6343c24fa5a10c8feaa2366) |
| [`tinygpsplus`](./libraries/tinygpsplus/) | NMEA-0183 GNSS / GPS Parser (NEO-6M) | `TinyGPSPlus.h` | [Pinout](https://www.riglib.com/en/components/gps-neo-6m) | [ESP32 Hardware UART Lab: NEO-6M GPS & DFPlayer](https://www.riglib.com/en/works/project_60094212cd557143450509b4d6e1b267) |

### Communication, Storage & Audio (7)

| Library | Target Chip / Protocol | Primary Header | Pinout & Specs | Try Live in Browser |
| --- | --- | --- | --- | --- |
| [`dfrobot-dfplayer-mini`](./libraries/dfrobot-dfplayer-mini/) | DFPlayer Mini / YX5200-24SS UART Audio Player | `DFRobotDFPlayerMini.h` | [Pinout](https://www.riglib.com/en/components/audio-dfplayer-mini) | [ESP32 Hardware UART Lab: GPS & DFPlayer Audio](https://www.riglib.com/en/works/project_60094212cd557143450509b4d6e1b267) |
| [`irremote`](./libraries/irremote/) | NEC / NEC2 38 kHz Infrared Receiver & TX | `IRremote.hpp` | [Pinout](https://www.riglib.com/en/components/ir-receiver-module) | [NEC 38 kHz IR Remote Smart Home Console](https://www.riglib.com/en/works/project_77a9a9146d708b3c42421ac45d1a1cec) |
| [`mcp-can`](./libraries/mcp-can/) | Microchip MCP2515 SPI CAN 2.0B Controller | `mcp_can.h` | [Pinout](https://www.riglib.com/en/components/can-mcp2515-module) | [Dual-Node MCP2515 Physical CAN Bus Telemetry](https://www.riglib.com/en/works/project_dd0d8bfa85e66ffc20900c96a1d3c7a9) |
| [`mfrc522`](./libraries/mfrc522/) | NXP MFRC522 13.56 MHz SPI RFID / ISO14443A | `MFRC522.h` | [Pinout](https://www.riglib.com/en/components/rfid-rc522) | [RC522 13.56 MHz RFID Smart Access Gate](https://www.riglib.com/en/works/project_0fcccad7ba2fffd9950fc816e79dd36e) |
| [`ntpclient`](./libraries/ntpclient/) | RFC 5905 NTP Time Client over Arduino UDP | `NTPClient.h` | [Pinout](https://www.riglib.com/en/components/esp32-devkitc-v4-wroom-32e-n4) | [ESP32 Wi-Fi, MQTT & WebServer Environment Node](https://www.riglib.com/en/works/project_0813171d4ffd1da18cca09b53d9759c5) |
| [`onewire`](./libraries/onewire/) | 1-Wire Open-Drain Bus, ROM Search & CRC-8/16 | `OneWire.h` | [Pinout](https://www.riglib.com/en/components/temperature-ds18b20-to92) | [Arduino DS18B20 1-Wire Temperature Alarm](https://www.riglib.com/en/works/project_19620a02c925d708d7987d2874b112c2) |
| [`sd`](./libraries/sd/) | SPI SD v2.0 / SDHC + FAT16 File System | `SD.h` | [Pinout](https://www.riglib.com/en/components/storage-microsd-spi) | [ILI9341 Touch TFT & MicroSD FAT16 Data Logger](https://www.riglib.com/en/works/project_9a215ac415eb63ca94080849121b7ac6) |

### Motors, Actuators & GPIO (3)

| Library | Target Chip / Protocol | Primary Header | Pinout & Specs | Try Live in Browser |
| --- | --- | --- | --- | --- |
| [`accelstepper`](./libraries/accelstepper/) | Trapezoidal Stepper Planner (A4988 / 4-Wire) | `AccelStepper.h` | [Pinout](https://www.riglib.com/en/components/stepper-nema17-a4988) | [NEMA17 Stepper & A4988 Microstepping Stage](https://www.riglib.com/en/works/project_1081e32476ee0c57c7e31c4d39db9add) |
| [`adafruit-mcp23017-arduino-library`](./libraries/adafruit-mcp23017-arduino-library/) | Microchip MCP23017 / MCP23008 I2C GPIO Expander | `Adafruit_MCP23X17.h` | [Pinout](https://www.riglib.com/en/components/io-mcp23017-e-sp) | [MCP23017 16-Bit I2C GPIO Expander & RTC](https://www.riglib.com/en/works/project_b8558334a372bc87a43046e04c6aa385) |
| [`servo`](./libraries/servo/) | 50 Hz PWM Servo Multiplexer (MIT Clean-Room) | `Servo.h` | [Pinout](https://www.riglib.com/en/components/servo) | [Arduino Mega 2560 Dual-Servo & RGB Mixer](https://www.riglib.com/en/works/project_db588afe97b5e6d02d673d18b9323247) |

### Input, Touch & USB HID (6)

| Library | Target Chip / Protocol | Primary Header | Pinout & Specs | Try Live in Browser |
| --- | --- | --- | --- | --- |
| [`adafruit-mpr121`](./libraries/adafruit-mpr121/) | NXP MPR121 12-Channel Capacitive Touch (I2C) | `Adafruit_MPR121.h` | [Pinout](https://www.riglib.com/en/components/touch-mpr121-12ch) | [MPR121 12-Channel Capacitive Touch Piano](https://www.riglib.com/en/works/project_9de03cb8c08795676743496343ae4bba) |
| [`encoder`](./libraries/encoder/) | Quadrature Rotary Encoder Decoder (KY-040) | `Encoder.h` | [Pinout](https://www.riglib.com/en/components/rotary-encoder-ky040) | [ESP32 Quadrature Rotary Encoder Monitor](https://www.riglib.com/en/works/project_2c57781ef3a6d65cacfdd7f1bd60e6d0) |
| [`keyboard`](./libraries/keyboard/) | USB HID Boot Keyboard (ATmega32U4 / PluggableUSB) | `Keyboard.h` | [Pinout](https://www.riglib.com/en/components/arduino-leonardo) | [Arduino Leonardo USB HID](https://www.riglib.com/en/components/arduino-leonardo) |
| [`keypad`](./libraries/keypad/) | Matrix Keypad Scanner (MIT Replacement for GPL) | `Keypad.h` | [Pinout](https://www.riglib.com/en/components/keypad-membrane-matrix-4x4) | [Arduino Mega 2560 4×4 Keypad Smart Door Lock](https://www.riglib.com/en/works/project_40d60e007356f71c91263929e94d5be9) |
| [`mouse`](./libraries/mouse/) | USB HID Boot Mouse (ATmega32U4 / PluggableUSB) | `Mouse.h` | [Pinout](https://www.riglib.com/en/components/arduino-leonardo) | [Arduino Leonardo USB HID](https://www.riglib.com/en/components/arduino-leonardo) |
| [`xpt2046-touchscreen`](./libraries/xpt2046-touchscreen/) | XPT2046 4-Wire Resistive Touch Controller (SPI) | `XPT2046_Touchscreen.h` | [Pinout](https://www.riglib.com/en/components/display-tft-ili9341-240x320) | [ILI9341 240×320 Touch TFT & MicroSD Logger](https://www.riglib.com/en/works/project_9a215ac415eb63ca94080849121b7ac6) |

### Utilities, Time & Bus Layers (3)

| Library | Target Chip / Protocol | Primary Header | Pinout & Specs | Try Live in Browser |
| --- | --- | --- | --- | --- |
| [`adafruit-busio`](./libraries/adafruit-busio/) | I2C / SPI / Register Abstraction Layer | `Adafruit_BusIO_Register.h` | [Pinout](https://www.riglib.com/en/components/sensor-bme280-i2c) | [ESP32-C3 I2C Sensor & OLED Environment Node](https://www.riglib.com/en/works/project_b9cf208e08d5ecf6a02ea728cda34cde) |
| [`arduinojson`](./libraries/arduinojson/) | RFC 8259 JSON Parser, DOM & Serializer | `ArduinoJson.h` | [Pinout](https://www.riglib.com/en/components/esp32-devkitc-v4-wroom-32e-n4) | [ESP32 Wi-Fi, MQTT & JSON Telemetry Node](https://www.riglib.com/en/works/project_0813171d4ffd1da18cca09b53d9759c5) |
| [`rtclib`](./libraries/rtclib/) | DS1307 / DS3231 Real-Time Clock & DateTime | `RTClib.h` | [Pinout](https://www.riglib.com/en/components/rtc-ds1307) | [DS1307 RTC Calendar & CR2032 Backup Alarm](https://www.riglib.com/en/works/project_08fd5e6013d8661fc1929858e338eb2f) |

## Installation

### Arduino IDE
1. Clone or download this repository.
2. Copy any folder under `libraries/<library-name>/` into your local Arduino sketchbook `libraries/` folder (for example `~/Documents/Arduino/libraries/`), or compress an individual subfolder as a `.zip` and import via **Sketch → Include Library → Add .ZIP Library...**.
3. If a library lists a dependency (for example `adafruit-ssd1306` depends on `adafruit-gfx-library` and `adafruit-busio`), copy those folders as well.

### PlatformIO
Add the repository's `libraries/` directory to your `platformio.ini`:

```ini
[env:uno]
platform = atmelavr
board = uno
framework = arduino
lib_extra_dirs = path/to/arduino-libraries/libraries
```

### Zero-Install Browser Simulation
All 38 libraries are pre-installed in the [**Riglib Online Circuit Simulator**](https://www.riglib.com/en) — open any [online simulator hub](https://www.riglib.com/en/simulators), [pinout & reference guide](https://www.riglib.com/en/reference), [component pinout page](https://www.riglib.com/en/components), or [community circuit](https://www.riglib.com/en/works) to compile and simulate real firmware alongside analog and digital circuits right in your browser or on iPad. Looking for complete multi-architecture firmware & circuit examples? See [**`riglib-dev/mcu-circuit-examples`**](https://github.com/riglib-dev/mcu-circuit-examples).

## Clean-Room Policy & Trademark Disclaimer

- All source files in this repository were written independently by Riglib from public hardware datasheets, application notes, and open protocol standards (such as RFC 8259, RFC 5905, NMEA-0183, ISO/IEC 14443-3A, and FAT16).
- Third-party product, brand, chip, and library names (including **Arduino**, **Adafruit**, **ArduinoJson**, **FastLED**, **DFRobot**, **Bosch**, **Microchip**, **Texas Instruments**, **NXP**, **InvenSense**, **Melexis**, **Solomon Systech**, and **Ilitek**) are trademarks of their respective owners. Header and class names are kept solely for sketch-level API compatibility and do not imply endorsement or affiliation.
- Bundled core libraries (`Wire`, `SPI`) and upstream LGPL shims are intentionally excluded from this repository.

## License

All 38 libraries in this repository are released under the **MIT License**. See [`LICENSE`](./LICENSE) for the full text.
