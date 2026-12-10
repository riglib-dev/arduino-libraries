# Adafruit BME280 Library (`adafruit-bme280`) — Riglib Clean-Room MIT Implementation

> **Version**: `2.2.4` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room Bosch BME280 I2C temperature, pressure, and humidity driver implemented by Riglib from Bosch datasheet §4.2.3.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Bosch BME280 Temp / Pressure / Humidity (I2C)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/sensor-bme280-i2c) ([中文引脚图](https://www.riglib.com/components/sensor-bme280-i2c))
- **Try Live in Browser (No Install)**: [ESP32-C3 Smart Environment Monitor (BME280)](https://www.riglib.com/en/works/project_b9cf208e08d5ecf6a02ea728cda34cde) ([中文版](https://www.riglib.com/works/project_b9cf208e08d5ecf6a02ea728cda34cde))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_BME280.h`
- **Library Dependencies**: `adafruit-unified-sensor`, `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <Adafruit_BME280.h>

Adafruit_BME280 bme;

void setup() {
  Serial.begin(115200);
  bme.begin(0x76);
}

void loop() {
  Serial.print("T="); Serial.print(bme.readTemperature());
  Serial.print(" C, RH="); Serial.print(bme.readHumidity());
  Serial.print(" %, P="); Serial.print(bme.readPressure() / 100.0F);
  Serial.println(" hPa");
  delay(1000);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-bme280` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_BME280.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
