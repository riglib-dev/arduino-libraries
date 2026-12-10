# GY521 (`gy521`) — Riglib Clean-Room MIT Implementation

> **Version**: `0.6.1` | **License**: MIT | **Category**: Sensors & Measurement

Independent clean-room InvenSense MPU-6050 I2C driver implemented by Riglib from register map RM-MPU-6000A-00.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: InvenSense MPU-6050 6-Axis IMU (I2C)
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/motion-mpu6050) ([中文引脚图](https://www.riglib.com/components/motion-mpu6050))
- **Try Live in Browser (No Install)**: [Arduino UNO to 3.3V MPU6050 via BSS138 Shifter](https://www.riglib.com/en/works/project_3cc75640f772aa5c5a50ce8c963c2598) ([中文版](https://www.riglib.com/works/project_3cc75640f772aa5c5a50ce8c963c2598))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `GY521.h`, `GY521_registers.h`
- **Library Dependencies**: `wire`

## Quick Start

```cpp
#include <Wire.h>
#include <GY521.h>

GY521 imu(0x68);

void setup() {
  Serial.begin(115200);
  Wire.begin();
  imu.begin();
}

void loop() {
  imu.read();
  Serial.print("Pitch="); Serial.print(imu.getPitch());
  Serial.print(" Roll="); Serial.println(imu.getRoll());
  delay(100);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/gy521` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <GY521.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
