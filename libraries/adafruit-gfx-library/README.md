# Adafruit GFX Library (`adafruit-gfx-library`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.12.6` | **License**: MIT | **Category**: Displays & LEDs

Independent clean-room 2D graphics core, canvas buffers, and original 5x7 ASCII font implemented by Riglib.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: 2D Graphics Core + 5×7 Font
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/display-ssd1306-096) ([中文引脚图](https://www.riglib.com/components/display-ssd1306-096))
- **Try Live in Browser (No Install)**: [ESP32-S3 I2S Audio & OLED Display](https://www.riglib.com/en/works/project_8d424bb00a01e2fe868641b6625bc9d7) ([中文版](https://www.riglib.com/works/project_8d424bb00a01e2fe868641b6625bc9d7))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_GFX.h`, `Adafruit_GrayOLED.h`, `Adafruit_SPITFT.h`, `Adafruit_SPITFT_Macros.h`, `gfxfont.h`
- **Library Dependencies**: `adafruit-busio`, `spi`, `wire`

## Quick Start

```cpp
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

void setup() {
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(8, 12);
  display.println("Riglib Clean-Room GFX");
  display.drawRect(4, 4, 120, 56, SSD1306_WHITE);
  display.display();
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-gfx-library` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_GFX.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
