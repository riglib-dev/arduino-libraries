# Servo (`servo`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.3.0` | **License**: MIT | **Category**: Motors, Actuators & GPIO

Independent clean-room AVR Timer1 50 Hz servo multiplexer implemented by Riglib; no upstream LGPL code used.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: 50 Hz PWM Servo Multiplexer (MIT Clean-Room)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/servo) ([中文引脚图](https://www.riglib.com/components/servo))
- **Try Live in Browser (No Install)**: [Arduino Mega 2560 Dual-Servo & RGB Mixer](https://www.riglib.com/en/works/project_db588afe97b5e6d02d673d18b9323247) ([中文版](https://www.riglib.com/works/project_db588afe97b5e6d02d673d18b9323247))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `Servo.h`, `avr/ServoTimers.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <Servo.h>

Servo arm;

void setup() {
  arm.attach(9);
}

void loop() {
  arm.write(30);  delay(800);
  arm.write(150); delay(800);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/servo` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <Servo.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
