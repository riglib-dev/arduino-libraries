# TinyGPSPlus (`tinygpsplus`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.0.3` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room NMEA-0183 GNSS sentence parser ($GPRMC/$GPGGA) implemented by Riglib.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: NMEA-0183 GNSS / GPS Parser (NEO-6M)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/gps-neo-6m) ([中文引脚图](https://www.riglib.com/components/gps-neo-6m))
- **Try Live in Browser (No Install)**: [ESP32 Hardware UART Lab: NEO-6M GPS & DFPlayer](https://www.riglib.com/en/works/project_60094212cd557143450509b4d6e1b267) ([中文版](https://www.riglib.com/works/project_60094212cd557143450509b4d6e1b267))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `TinyGPSPlus.h`, `TinyGPS++.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <TinyGPSPlus.h>

TinyGPSPlus gps;

void setup() {
  Serial.begin(115200);
  Serial1.begin(9600);
}

void loop() {
  while (Serial1.available()) gps.encode(Serial1.read());
  if (gps.location.isUpdated()) {
    Serial.print(gps.location.lat(), 6);
    Serial.print(", ");
    Serial.println(gps.location.lng(), 6);
  }
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/tinygpsplus` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <TinyGPSPlus.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
