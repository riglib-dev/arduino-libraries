# Adafruit MPR121 (`adafruit-mpr121`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.1.3` | **License**: MIT | **Category**: Input, Touch & USB HID

Independent clean-room NXP MPR121 12-channel I2C capacitive touch controller driver implemented by Riglib from datasheet.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: NXP MPR121 12-Channel Capacitive Touch (I2C)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/touch-mpr121-12ch) ([中文引脚图](https://www.riglib.com/components/touch-mpr121-12ch))
- **Try Live in Browser (No Install)**: [MPR121 12-Channel Capacitive Touch Piano](https://www.riglib.com/en/works/project_9de03cb8c08795676743496343ae4bba) ([中文版](https://www.riglib.com/works/project_9de03cb8c08795676743496343ae4bba))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_MPR121.h`
- **Library Dependencies**: `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <Adafruit_MPR121.h>

Adafruit_MPR121 cap;

void setup() {
  Serial.begin(115200);
  cap.begin(0x5A);
}

void loop() {
  uint16_t touched = cap.touched();
  if (touched) Serial.println(touched, BIN);
  delay(50);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-mpr121` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_MPR121.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
