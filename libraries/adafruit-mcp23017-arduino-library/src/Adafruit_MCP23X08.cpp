// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_MCP23X08.h"

Adafruit_MCP23X08::Adafruit_MCP23X08() {
  pinCount = 8;
}

uint8_t Adafruit_MCP23X08::readGPIO() {
  return readReg(MCP23XXX_GPIO, 0);
}

void Adafruit_MCP23X08::writeGPIO(uint8_t value) {
  writeReg(MCP23XXX_GPIO, 0, value);
}
