# DallasTemperature (`dallastemperature`) — Riglib Clean-Room MIT Implementation

> **Version**: `4.0.5` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room DS18B20/DS18S20/DS1822 1-Wire thermometer driver implemented by Riglib from datasheet 19-7487.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: DS18B20 / DS18S20 / DS1822 1-Wire Thermometer
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/temperature-ds18b20-to92) ([中文引脚图](https://www.riglib.com/components/temperature-ds18b20-to92))
- **Try Live in Browser (No Install)**: [Arduino DS18B20 Temperature Alarm](https://www.riglib.com/en/works/project_19620a02c925d708d7987d2874b112c2) ([中文版](https://www.riglib.com/works/project_19620a02c925d708d7987d2874b112c2))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `DallasTemperature.h`
- **Library Dependencies**: `onewire`

## Quick Start

```cpp
#include <OneWire.h>
#include <DallasTemperature.h>

OneWire oneWire(4);
DallasTemperature sensors(&oneWire);

void setup() {
  Serial.begin(115200);
  sensors.begin();
}

void loop() {
  sensors.requestTemperatures();
  Serial.print("Temp: ");
  Serial.print(sensors.getTempCByIndex(0));
  Serial.println(" C");
  delay(1000);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/dallastemperature` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <DallasTemperature.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
