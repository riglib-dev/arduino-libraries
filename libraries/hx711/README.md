# HX711 Arduino Library (`hx711`) — Riglib Clean-Room MIT Implementation

> **Version**: `0.7.5` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room Avia Semiconductor HX711 24-bit bridge load-cell ADC driver implemented by Riglib from datasheet.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Avia HX711 24-Bit Load-Cell Bridge ADC
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/loadcell-hx711-module) ([中文引脚图](https://www.riglib.com/components/loadcell-hx711-module))
- **Try Live in Browser (No Install)**: [HX711 24-Bit Precision Digital Scale](https://www.riglib.com/en/works/project_1e18a405c6343c24fa5a10c8feaa2366) ([中文版](https://www.riglib.com/works/project_1e18a405c6343c24fa5a10c8feaa2366))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `HX711.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <HX711.h>

HX711 scale;

void setup() {
  Serial.begin(115200);
  scale.begin(3, 2); // DOUT, SCK
  scale.set_scale(420.0f);
  scale.tare();
}

void loop() {
  if (scale.is_ready()) {
    Serial.print("Weight: ");
    Serial.print(scale.get_units(5), 1);
    Serial.println(" g");
  }
  delay(250);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/hx711` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <HX711.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
