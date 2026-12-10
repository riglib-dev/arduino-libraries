# Adafruit SSD1306 (`adafruit-ssd1306`) — Riglib Clean-Room MIT Implementation

> **Version**: `2.5.17` | **License**: MIT | **Category**: Displays & LEDs

Independent clean-room Solomon Systech SSD1306 I2C/SPI OLED display driver implemented by Riglib from datasheet Rev. 1.1.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: SSD1306 128×64 / 128×32 OLED (I2C/SPI)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/display-ssd1306-096) ([中文引脚图](https://www.riglib.com/components/display-ssd1306-096))
- **Try Live in Browser (No Install)**: [ESP32-S3 I2S Mic & SSD1306 OLED Monitor](https://www.riglib.com/en/works/project_8d424bb00a01e2fe868641b6625bc9d7) ([中文版](https://www.riglib.com/works/project_8d424bb00a01e2fe868641b6625bc9d7))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_SSD1306.h`, `splash.h`
- **Library Dependencies**: `adafruit-gfx-library`, `spi`, `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 oled(128, 64, &Wire, -1);

void setup() {
  Wire.begin();
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.println("SSD1306 Ready!");
  oled.display();
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-ssd1306` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_SSD1306.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
