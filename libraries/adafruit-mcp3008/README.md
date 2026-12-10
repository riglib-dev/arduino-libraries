# Adafruit MCP3008 (`adafruit-mcp3008`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.3.3` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room Microchip MCP3008 10-bit SPI ADC driver implemented by Riglib from datasheet DS21295D.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Microchip MCP3008 8-Ch 10-Bit SPI ADC
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/adc-mcp3008-i-p) ([中文引脚图](https://www.riglib.com/components/adc-mcp3008-i-p))
- **Try Live in Browser (No Install)**: [MCP3008 8-Channel SPI ADC & NTC Thermometer](https://www.riglib.com/en/works/project_35167fdadf6a1142c73395aa34aa31e1) ([中文版](https://www.riglib.com/works/project_35167fdadf6a1142c73395aa34aa31e1))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_MCP3008.h`
- **Library Dependencies**: `adafruit-busio`, `spi`

## Quick Start

```cpp
#include <SPI.h>
#include <Adafruit_MCP3008.h>

Adafruit_MCP3008 adc;

void setup() {
  Serial.begin(115200);
  adc.begin(10); // CS pin
}

void loop() {
  Serial.println(adc.readADC(0));
  delay(200);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-mcp3008` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_MCP3008.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
