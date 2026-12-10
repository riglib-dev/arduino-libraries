# SD (`sd`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.3.0` | **License**: MIT | **Category**: Communication, Storage & Audio

Independent clean-room SPI SD v2.0 / SDHC and FAT16 file system library implemented by Riglib from the SD Physical Layer Simplified Specification and FAT16 specification.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: SPI SD v2.0 / SDHC + FAT16 File System
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/storage-microsd-spi) ([中文引脚图](https://www.riglib.com/components/storage-microsd-spi))
- **Try Live in Browser (No Install)**: [ILI9341 Touch TFT & MicroSD FAT16 Data Logger](https://www.riglib.com/en/works/project_9a215ac415eb63ca94080849121b7ac6) ([中文版](https://www.riglib.com/works/project_9a215ac415eb63ca94080849121b7ac6))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `SD.h`
- **Library Dependencies**: `spi`

## Quick Start

```cpp
#include <SPI.h>
#include <SD.h>

void setup() {
  Serial.begin(115200);
  if (SD.begin(4)) {
    File f = SD.open("log.txt", FILE_WRITE);
    if (f) {
      f.println("Riglib FAT16 boot log");
      f.close();
    }
  }
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/sd` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <SD.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
