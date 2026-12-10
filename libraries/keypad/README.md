# Keypad (`keypad`) — Riglib Clean-Room MIT Implementation

> **Version**: `3.1.1` | **License**: MIT | **Category**: Input, Touch & USB HID

Independent clean-room matrix keypad scanner implemented by Riglib; no upstream GPL code used.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Matrix Keypad Scanner (MIT Replacement for GPL)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/keypad-membrane-matrix-4x4) ([中文引脚图](https://www.riglib.com/components/keypad-membrane-matrix-4x4))
- **Try Live in Browser (No Install)**: [Arduino Mega 2560 4×4 Keypad Smart Door Lock](https://www.riglib.com/en/works/project_40d60e007356f71c91263929e94d5be9) ([中文版](https://www.riglib.com/works/project_40d60e007356f71c91263929e94d5be9))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Key.h`, `Keypad.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <Keypad.h>

const byte ROWS = 4, COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'}, {'4','5','6','B'},
  {'7','8','9','C'}, {'*','0','#','D'}
};
byte rowPins[ROWS] = {9, 8, 7, 6};
byte colPins[COLS] = {5, 4, 3, 2};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() { Serial.begin(115200); }
void loop() {
  if (char k = keypad.getKey()) Serial.println(k);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/keypad` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Keypad.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
