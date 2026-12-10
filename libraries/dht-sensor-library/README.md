# DHT sensor library (`dht-sensor-library`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.4.7` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room Aosong DHT11/DHT22 single-wire driver implemented by Riglib from hardware timing specifications.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Aosong DHT11 / DHT22 Single-Wire Sensor
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/sensor-dht-module) ([中文引脚图](https://www.riglib.com/components/sensor-dht-module))
- **Try Live in Browser (No Install)**: [Smart Hydroponic Greenhouse Monitor (DHT)](https://www.riglib.com/en/works/project_35602b56bad0317ad095a1e2b3cedc61) ([中文版](https://www.riglib.com/works/project_35602b56bad0317ad095a1e2b3cedc61))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `DHT.h`, `DHT_U.h`
- **Library Dependencies**: `adafruit-unified-sensor`

## Quick Start

```cpp
#include <DHT.h>

DHT dht(2, DHT22);

void setup() {
  Serial.begin(115200);
  dht.begin();
}

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (!isnan(h) && !isnan(t)) {
    Serial.print("T="); Serial.print(t);
    Serial.print(" C, H="); Serial.print(h); Serial.println(" %");
  }
  delay(2000);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/dht-sensor-library` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <DHT.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
