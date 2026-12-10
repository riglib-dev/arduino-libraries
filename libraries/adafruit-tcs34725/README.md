# Adafruit TCS34725 (`adafruit-tcs34725`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.4.4` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room AMS TCS34725 I2C RGBC optical color sensor driver implemented by Riglib from datasheet.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: AMS TCS34725 RGBC Optical Color Sensor
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/color-sensor-tcs34725) ([中文引脚图](https://www.riglib.com/components/color-sensor-tcs34725))
- **Try Live in Browser (No Install)**: [RGB Optical Coupling & TCS34725 Color Meter](https://www.riglib.com/en/works/project_d298827b2392da8131c0865623db5c0e) ([中文版](https://www.riglib.com/works/project_d298827b2392da8131c0865623db5c0e))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_TCS34725.h`
- **Library Dependencies**: `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <Adafruit_TCS34725.h>

Adafruit_TCS34725 tcs(TCS34725_INTEGRATIONTIME_50MS, TCS34725_GAIN_4X);

void setup() {
  Serial.begin(115200);
  tcs.begin();
}

void loop() {
  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);
  Serial.print("R="); Serial.print(r);
  Serial.print(" G="); Serial.print(g);
  Serial.print(" B="); Serial.print(b);
  Serial.print(" C="); Serial.println(c);
  delay(300);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-tcs34725` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_TCS34725.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
