# MFRC522 (`mfrc522`) — Riglib Clean-Room MIT Implementation

> **Version**: `1.4.12` | **License**: MIT | **Category**: Communication, Storage & Audio

Independent clean-room NXP MFRC522 SPI RFID and ISO/IEC 14443-3A driver implemented by Riglib from datasheet Rev. 3.9.

Part of [**Riglib Clean-Room Embedded C++ Libraries**](https://github.com/riglib-dev/arduino-libraries) — independently written from official chip datasheets for real hardware (AVR, STM32, ESP32, RP2040, Renesas RA4M1) and the [Riglib Online Circuit Simulator](https://www.riglib.com/en).

## Hardware & Interactive Links

- **Target Hardware / Protocol**: NXP MFRC522 13.56 MHz SPI RFID / ISO14443A
- **Pinout & Specs**: [View interactive pinout & specs on Riglib](https://www.riglib.com/en/components/rfid-rc522) ([中文引脚图](https://www.riglib.com/components/rfid-rc522))
- **Try Live in Browser (No Install)**: [RC522 13.56 MHz RFID Smart Access Gate](https://www.riglib.com/en/works/project_0fcccad7ba2fffd9950fc816e79dd36e) ([中文版](https://www.riglib.com/works/project_0fcccad7ba2fffd9950fc816e79dd36e))
- **Built-in Libraries Reference**: [Riglib Docs](https://www.riglib.com/en/docs/built-in-libraries)

## Headers & Dependencies

- **Headers**: `MFRC522.h`, `MFRC522Extended.h`, `deprecated.h`, `require_cpp11.h`
- **Library Dependencies**: `spi`

## Quick Start

```cpp
#include <SPI.h>
#include <MFRC522.h>

MFRC522 rfid(10, 9); // SS, RST

void setup() {
  Serial.begin(115200);
  SPI.begin();
  rfid.PCD_Init();
}

void loop() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i], HEX); Serial.print(" ");
  }
  Serial.println();
  rfid.PICC_HaltA();
}
```

## Installation

- **Arduino IDE**: Copy this `libraries/mfrc522` folder into your Arduino `libraries/` directory (or zip this folder and use **Sketch → Include Library → Add .ZIP Library...**).
- **PlatformIO**: Reference this subfolder via `lib_extra_dirs` or copy it into your project's `lib/` directory.
- **Zero-Install Browser Simulation**: Open [Riglib](https://www.riglib.com/en) and `#include <MFRC522.h>` directly — all 38 clean-room libraries are pre-installed in the online compiler.

## Clean-Room & Trademark Notice

This library is an independent MIT-licensed implementation created by Riglib from public hardware datasheets and protocol specifications. Any third-party product, chip, or library names mentioned for API compatibility are trademarks of their respective owners and do not imply endorsement or affiliation.

## License

MIT License — see [`LICENSE`](./LICENSE).
