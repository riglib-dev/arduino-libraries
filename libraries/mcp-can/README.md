# mcp_can (`mcp-can`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.5.1` | **License**: MIT | **Category**: Communication, Storage & Audio

Independent clean-room Microchip MCP2515 SPI CAN 2.0B controller driver implemented by Riglib from datasheet.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: Microchip MCP2515 SPI CAN 2.0B Controller
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/can-mcp2515-module) ([中文引脚图](https://www.riglib.com/components/can-mcp2515-module))
- **Try Live in Browser (No Install)**: [Dual-Node MCP2515 Physical CAN Bus Telemetry](https://www.riglib.com/en/works/project_dd0d8bfa85e66ffc20900c96a1d3c7a9) ([中文版](https://www.riglib.com/works/project_dd0d8bfa85e66ffc20900c96a1d3c7a9))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `mcp_can.h`
- **Library Dependencies**: `spi`

## Quick Start

```cpp
#include <SPI.h>
#include <mcp_can.h>

MCP_CAN CAN0(10); // CS pin

void setup() {
  Serial.begin(115200);
  if (CAN0.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) == CAN_OK) {
    CAN0.setMode(MCP_NORMAL);
  }
}

void loop() {
  byte data[4] = {0x01, 0x02, 0x03, 0x04};
  CAN0.sendMsgBuf(0x100, 0, 4, data);
  delay(1000);
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/mcp-can` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <mcp_can.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
