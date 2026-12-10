# Adafruit MLX90614 (`adafruit-mlx90614`) — Riglib Clean-Room MIT Implementation

> **Version**: `2.1.5` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room Melexis MLX90614 SMBus/I2C infrared thermometer driver implemented by Riglib from datasheet.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Melexis MLX90614 Non-Contact IR Thermometer
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/ir-temp-mlx90614) ([中文引脚图](https://www.riglib.com/components/ir-temp-mlx90614))
- **Try Live in Browser (No Install)**: [Thermal Coupling Lab with MLX90614 IR Sensor](https://www.riglib.com/en/works/project_f1137d54f27d0df27430c5843d9ef30e) ([中文版](https://www.riglib.com/works/project_f1137d54f27d0df27430c5843d9ef30e))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_MLX90614.h`
- **Library Dependencies**: `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <Adafruit_MLX90614.h>

Adafruit_MLX90614 mlx;

void setup() {
  Serial.begin(115200);
  mlx.begin();
}

void loop() {
  Serial.print("Ambient="); Serial.print(mlx.readAmbientTempC());
  Serial.print(" C, Object="); Serial.print(mlx.readObjectTempC());
  Serial.println(" C");
  delay(500);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-mlx90614` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_MLX90614.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
