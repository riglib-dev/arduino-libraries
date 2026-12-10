# Adafruit BusIO (`adafruit-busio`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.17.4` | **License**: MIT | **Category**: Utilities, Time & Bus Layers

Independent clean-room I2C/SPI/register bus abstraction implemented by Riglib; no upstream code used.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: I2C / SPI / Register Abstraction Layer
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/sensor-bme280-i2c) ([中文引脚图](https://www.riglib.com/components/sensor-bme280-i2c))
- **Try Live in Browser (No Install)**: [ESP32-C3 I2C Sensor & OLED Environment Node](https://www.riglib.com/en/works/project_b9cf208e08d5ecf6a02ea728cda34cde) ([中文版](https://www.riglib.com/works/project_b9cf208e08d5ecf6a02ea728cda34cde))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_BusIO_Register.h`, `Adafruit_GenericDevice.h`, `Adafruit_I2CDevice.h`, `Adafruit_I2CRegister.h`, `Adafruit_SPIDevice.h`
- **Library Dependencies**: `spi`, `wire`

## Quick Start

```cpp
#include <Adafruit_I2CDevice.h>
#include <Adafruit_BusIO_Register.h>

Adafruit_I2CDevice dev(0x76, &Wire);

void setup() {
  Serial.begin(115200);
  if (dev.begin()) {
    Adafruit_BusIO_Register chipId(&dev, 0xD0, 1);
    Serial.println(chipId.read(), HEX);
  }
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-busio` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_BusIO_Register.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
