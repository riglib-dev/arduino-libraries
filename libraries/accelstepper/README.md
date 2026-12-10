# AccelStepper (`accelstepper`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.64.0` | **License**: MIT | **Category**: Motors, Actuators & GPIO

Independent clean-room trapezoidal acceleration stepper motor planner (DRIVER/FULL/HALF modes) implemented by Riglib.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Trapezoidal Stepper Planner (A4988 / 4-Wire)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/stepper-nema17-a4988) ([中文引脚图](https://www.riglib.com/components/stepper-nema17-a4988))
- **Try Live in Browser (No Install)**: [NEMA17 Stepper & A4988 Microstepping Stage](https://www.riglib.com/en/works/project_1081e32476ee0c57c7e31c4d39db9add) ([中文版](https://www.riglib.com/works/project_1081e32476ee0c57c7e31c4d39db9add))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `AccelStepper.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <AccelStepper.h>

AccelStepper stepper(AccelStepper::DRIVER, 3, 2); // STEP, DIR

void setup() {
  stepper.setMaxSpeed(800);
  stepper.setAcceleration(400);
  stepper.moveTo(400);
}

void loop() {
  if (stepper.distanceToGo() == 0) stepper.moveTo(-stepper.currentPosition());
  stepper.run();
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/accelstepper` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <AccelStepper.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
