# OneWire (`onewire`) — Riglib Clean-Room MIT Implementation

> **Version**: `2.3.8` | **License**: MIT | **Category**: Communication, Storage & Audio

Independent clean-room 1-Wire open-drain bus protocol, ROM search (AN187), and CRC-8/16 implemented by Riglib.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: 1-Wire Open-Drain Bus, ROM Search & CRC-8/16
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/temperature-ds18b20-to92) ([中文引脚图](https://www.riglib.com/components/temperature-ds18b20-to92))
- **Try Live in Browser (No Install)**: [Arduino DS18B20 1-Wire Temperature Alarm](https://www.riglib.com/en/works/project_19620a02c925d708d7987d2874b112c2) ([中文版](https://www.riglib.com/works/project_19620a02c925d708d7987d2874b112c2))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `OneWire.h`, `util/OneWire_direct_gpio.h`, `util/OneWire_direct_regtype.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <OneWire.h>

OneWire bus(4);

void setup() {
  Serial.begin(115200);
  byte addr[8];
  while (bus.search(addr)) {
    for (int i = 0; i < 8; i++) Serial.print(addr[i], HEX);
    Serial.println();
  }
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/onewire` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <OneWire.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
