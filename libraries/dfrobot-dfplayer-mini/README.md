# DFRobotDFPlayerMini (`dfrobot-dfplayer-mini`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.0.6` | **License**: MIT | **Category**: Communication, Storage & Audio

Independent clean-room DFPlayer Mini / YX5200-24SS 9600-baud UART audio player driver implemented by Riglib from datasheet.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: DFPlayer Mini / YX5200-24SS UART Audio Player
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/audio-dfplayer-mini) ([中文引脚图](https://www.riglib.com/components/audio-dfplayer-mini))
- **Try Live in Browser (No Install)**: [ESP32 Hardware UART Lab: GPS & DFPlayer Audio](https://www.riglib.com/en/works/project_60094212cd557143450509b4d6e1b267) ([中文版](https://www.riglib.com/works/project_60094212cd557143450509b4d6e1b267))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `DFRobotDFPlayerMini.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <DFRobotDFPlayerMini.h>

DFRobotDFPlayerMini player;

void setup() {
  Serial1.begin(9600);
  if (player.begin(Serial1)) {
    player.volume(20);
    player.play(1);
  }
}

void loop() {}
```

## Installation

- **Arduino IDE**: Copy this `libraries/dfrobot-dfplayer-mini` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <DFRobotDFPlayerMini.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
