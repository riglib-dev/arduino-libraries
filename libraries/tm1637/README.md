# TM1637 (`tm1637`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.2.0` | **License**: MIT | **Category**: Displays & LEDs

Independent clean-room TM1637 4-digit 7-segment display driver implemented by Riglib from the Titan Micro TM1637 datasheet; no upstream LGPL code used.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: TM1637 4-Digit 7-Segment LED Display
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/display-tm1637) ([中文引脚图](https://www.riglib.com/components/display-tm1637))
- **Try Live in Browser (No Install)**: [Arduino Nano Ultrasonic Alarm with TM1637](https://www.riglib.com/en/works/project_9f0d3c3958b9efe0443883691dc8d64a) ([中文版](https://www.riglib.com/works/project_9f0d3c3958b9efe0443883691dc8d64a))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `TM1637Display.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <TM1637Display.h>

TM1637Display display(2, 3); // CLK, DIO

void setup() {
  display.setBrightness(0x0f);
  display.showNumberDecEx(1234, 0b01000000, true); // 12:34
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/tm1637` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <TM1637Display.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
