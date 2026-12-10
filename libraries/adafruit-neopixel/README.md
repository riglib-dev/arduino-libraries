# Adafruit NeoPixel (`adafruit-neopixel`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.15.5` | **License**: MIT | **Category**: Displays & LEDs

Independent clean-room WS2812B/SK6812 single-wire RGB/RGBW LED driver implemented by Riglib from Worldsemi timing specifications; no upstream LGPL code used.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: WS2812B / SK6812 Addressable RGB/RGBW LEDs
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/ws2812b-strip-16) ([中文引脚图](https://www.riglib.com/components/ws2812b-strip-16))
- **Try Live in Browser (No Install)**: [WS2812B RGB Ring & Capacitive Touch Lamp](https://www.riglib.com/en/works/project_5bffa276c4246a8d82f17799d559acdf) ([中文版](https://www.riglib.com/works/project_5bffa276c4246a8d82f17799d559acdf))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Adafruit_NeoPixel.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel strip(16, 6, NEO_GRB + NEO_KHZ800);

void setup() {
  strip.begin();
  strip.setBrightness(80);
  for (uint16_t i = 0; i < strip.numPixels(); i++) {
    strip.setPixelColor(i, strip.Color(0, 180, 255));
  }
  strip.show();
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/adafruit-neopixel` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Adafruit_NeoPixel.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
