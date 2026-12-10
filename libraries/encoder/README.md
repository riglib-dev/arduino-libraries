# Encoder (`encoder`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.4.4` | **License**: MIT | **Category**: Input, Touch & USB HID

Independent clean-room quadrature rotary encoder decoder implemented by Riglib with native AVR/STM32/ESP32/RP2040 interrupt support.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Quadrature Rotary Encoder Decoder (KY-040)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/rotary-encoder-ky040) ([中文引脚图](https://www.riglib.com/components/rotary-encoder-ky040))
- **Try Live in Browser (No Install)**: [ESP32 Quadrature Rotary Encoder Monitor](https://www.riglib.com/en/works/project_2c57781ef3a6d65cacfdd7f1bd60e6d0) ([中文版](https://www.riglib.com/works/project_2c57781ef3a6d65cacfdd7f1bd60e6d0))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Encoder.h`, `utility/direct_pin_read.h`, `utility/interrupt_config.h`, `utility/interrupt_pins.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <Encoder.h>

Encoder knob(2, 3);

void setup() { Serial.begin(115200); }

void loop() {
  static long last = 0;
  long pos = knob.read();
  if (pos != last) {
    last = pos;
    Serial.println(pos);
  }
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/encoder` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Encoder.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
