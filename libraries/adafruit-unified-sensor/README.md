# Adafruit Unified Sensor (`adafruit-unified-sensor`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.1.15` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room unified sensor interface types and base class implemented by Riglib; no upstream code used.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Unified Sensor Event Types & Base Class
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/sensor-bme280-i2c) ([中文引脚图](https://www.riglib.com/components/sensor-bme280-i2c))
- **Try Live in Browser (No Install)**: [ESP32-C3 Smart Environment Monitor](https://www.riglib.com/en/works/project_b9cf208e08d5ecf6a02ea728cda34cde) ([中文版](https://www.riglib.com/works/project_b9cf208e08d5ecf6a02ea728cda34cde))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_Sensor.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <Adafruit_Sensor.h>

// Shared sensor_t / sensors_event_t base definitions used by
// Adafruit-compatible sensor drivers (e.g., BME280, DHT).
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-unified-sensor` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_Sensor.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
