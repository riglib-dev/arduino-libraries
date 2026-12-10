# ArduinoJson (`arduinojson`) — Riglib Clean-Room MIT Implementation

> **Version**: `7.3.1` | **License**: MIT | **Category**: Utilities, Time & Bus Layers

Independent clean-room RFC 8259 JSON parser, DOM, and serializer compatible with ArduinoJson v6/v7 APIs, implemented by Riglib.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: RFC 8259 JSON Parser, DOM & Serializer
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/esp32-devkitc-v4-wroom-32e-n4) ([中文引脚图](https://www.riglib.com/components/esp32-devkitc-v4-wroom-32e-n4))
- **Try Live in Browser (No Install)**: [ESP32 Wi-Fi, MQTT & JSON Telemetry Node](https://www.riglib.com/en/works/project_0813171d4ffd1da18cca09b53d9759c5) ([中文版](https://www.riglib.com/works/project_0813171d4ffd1da18cca09b53d9759c5))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `ArduinoJson.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <ArduinoJson.h>

void setup() {
  Serial.begin(115200);
  JsonDocument doc;
  doc["device"] = "riglib-node";
  doc["temp"] = 24.5;
  serializeJson(doc, Serial);
  Serial.println();
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/arduinojson` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <ArduinoJson.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
