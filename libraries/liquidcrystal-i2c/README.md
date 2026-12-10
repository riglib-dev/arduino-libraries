# LiquidCrystal I2C (`liquidcrystal-i2c`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.1.2` | **License**: MIT | **Category**: Displays & LEDs

Independent implementation by Riglib from HD44780U and PCF8574 datasheets; no upstream library code used.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: HD44780 + PCF8574 I2C Character LCD
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/lcd1602-i2c) ([中文引脚图](https://www.riglib.com/components/lcd1602-i2c))
- **Try Live in Browser (No Install)**: [Mega 2560 Dual-Servo & I2C LCD1602 Controller](https://www.riglib.com/en/works/project_db588afe97b5e6d02d673d18b9323247) ([中文版](https://www.riglib.com/works/project_db588afe97b5e6d02d673d18b9323247))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `LiquidCrystal_I2C.h`
- **Library Dependencies**: `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Hello, Riglib!");
  lcd.setCursor(0, 1);
  lcd.print("MIT Clean-Room");
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/liquidcrystal-i2c` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <LiquidCrystal_I2C.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
