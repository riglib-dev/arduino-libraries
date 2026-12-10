# FastLED (`fastled`) — Riglib Clean-Room MIT Implementation

> **Version**: `3.9.4` | **License**: MIT | **Category**: Displays & LEDs

Independent clean-room WS2812B/WS2811/NeoPixel RGB/HSV LED strip driver implemented by Riglib.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: WS2812B / WS2811 RGB/HSV LED Strips
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/ws2812b-strip-16) ([中文引脚图](https://www.riglib.com/components/ws2812b-strip-16))
- **Try Live in Browser (No Install)**: [ESP32-C6 RISC-V Ambient Light Strip Node](https://www.riglib.com/en/works/project_1fccb7ab664dd0dd2c79faedd913099c) ([中文版](https://www.riglib.com/works/project_1fccb7ab664dd0dd2c79faedd913099c))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `FastLED.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <FastLED.h>

#define NUM_LEDS 16
#define DATA_PIN 6
CRGB leds[NUM_LEDS];

void setup() {
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(96);
}

void loop() {
  static uint8_t hue = 0;
  fill_rainbow(leds, NUM_LEDS, hue++, 16);
  FastLED.show();
  delay(30);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/fastled` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <FastLED.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
