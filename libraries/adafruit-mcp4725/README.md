# Adafruit MCP4725 (`adafruit-mcp4725`) — Riglib Clean-Room MIT Implementation

> **Version**: `2.0.2` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room Microchip MCP4725 12-bit I2C DAC driver implemented by Riglib from datasheet DS22039D.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Microchip MCP4725 12-Bit I2C DAC
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/dac-mcp4725a0t-e-ch) ([中文引脚图](https://www.riglib.com/components/dac-mcp4725a0t-e-ch))
- **Try Live in Browser (No Install)**: [Encoder Tachometer & MCP4725 12-Bit DAC Output](https://www.riglib.com/en/works/project_accd333218285b0935d3c69cc567222d) ([中文版](https://www.riglib.com/works/project_accd333218285b0935d3c69cc567222d))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_MCP4725.h`
- **Library Dependencies**: `adafruit-busio`, `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <Adafruit_MCP4725.h>

Adafruit_MCP4725 dac;

void setup() {
  dac.begin(0x62);
}

void loop() {
  dac.setVoltage(2048, false); // ~VDD / 2
  delay(500);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-mcp4725` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_MCP4725.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
