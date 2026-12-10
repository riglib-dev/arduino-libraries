# Adafruit INA219 (`adafruit-ina219`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.2.3` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room TI INA219 I2C shunt voltage, bus voltage, current, and power monitor driver implemented by Riglib from datasheet.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: TI INA219 High-Side I2C Current & Power Monitor
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/power-monitor-ina219) ([中文引脚图](https://www.riglib.com/components/power-monitor-ina219))
- **Try Live in Browser (No Install)**: [INA219 High-Side DC Voltage/Current/Power Meter](https://www.riglib.com/en/works/project_b3854f5079eacba0a5da87271dd02fe7) ([中文版](https://www.riglib.com/works/project_b3854f5079eacba0a5da87271dd02fe7))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_INA219.h`
- **Library Dependencies**: `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <Adafruit_INA219.h>

Adafruit_INA219 ina219;

void setup() {
  Serial.begin(115200);
  ina219.begin();
}

void loop() {
  Serial.print("Bus V="); Serial.print(ina219.getBusVoltage_V());
  Serial.print(" V, I="); Serial.print(ina219.getCurrent_mA());
  Serial.print(" mA, P="); Serial.print(ina219.getPower_mW());
  Serial.println(" mW");
  delay(500);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-ina219` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_INA219.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
