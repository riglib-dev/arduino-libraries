# XPT2046_Touchscreen (`xpt2046-touchscreen`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.4.0` | **License**: MIT | **Category**: Input, Touch & USB HID

Independent clean-room XPT2046 4-wire resistive touch screen SPI driver implemented by Riglib from the XPTEK XPT2046 datasheet.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: XPT2046 4-Wire Resistive Touch Controller (SPI)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/display-tft-ili9341-240x320) ([中文引脚图](https://www.riglib.com/components/display-tft-ili9341-240x320))
- **Try Live in Browser (No Install)**: [ILI9341 240×320 Touch TFT & MicroSD Logger](https://www.riglib.com/en/works/project_9a215ac415eb63ca94080849121b7ac6) ([中文版](https://www.riglib.com/works/project_9a215ac415eb63ca94080849121b7ac6))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `XPT2046_Touchscreen.h`
- **Library Dependencies**: `spi`

## Quick Start

```cpp
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

XPT2046_Touchscreen ts(7); // CS pin

void setup() {
  Serial.begin(115200);
  ts.begin();
}

void loop() {
  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    Serial.print(p.x); Serial.print(", "); Serial.println(p.y);
  }
  delay(40);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/xpt2046-touchscreen` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <XPT2046_Touchscreen.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
