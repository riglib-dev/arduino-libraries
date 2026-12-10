# IRremote (`irremote`) — Riglib Clean-Room MIT Implementation

> **Version**: `4.7.1` | **License**: MIT | **Category**: Communication, Storage & Audio

Independent clean-room interrupt-driven NEC/NEC2 38 kHz IR receiver and transmitter implemented by Riglib with zero timer conflicts.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: NEC / NEC2 38 kHz Infrared Receiver & TX
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/ir-receiver-module) ([中文引脚图](https://www.riglib.com/components/ir-receiver-module))
- **Try Live in Browser (No Install)**: [NEC 38 kHz IR Remote Smart Home Console](https://www.riglib.com/en/works/project_77a9a9146d708b3c42421ac45d1a1cec) ([中文版](https://www.riglib.com/works/project_77a9a9146d708b3c42421ac45d1a1cec))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `IRremote.hpp`, `IRremote.h`, `IRProtocol.h`, `IRVersion.h`, `TinyIR.h`
- **Library Dependencies**: None (uses standard Arduino core / `Wire` / `SPI` where applicable)

## Quick Start

```cpp
#include <IRremote.hpp>

void setup() {
  Serial.begin(115200);
  IrReceiver.begin(2, ENABLE_LED_FEEDBACK);
}

void loop() {
  if (IrReceiver.decode()) {
    Serial.println(IrReceiver.decodedIRData.command, HEX);
    IrReceiver.resume();
  }
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/irremote` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <IRremote.hpp>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
