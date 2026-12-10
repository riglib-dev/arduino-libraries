// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include "Adafruit_MCP23XXX.h"

class Adafruit_MCP23X08 : public Adafruit_MCP23XXX {
public:
  Adafruit_MCP23X08();
  uint8_t readGPIO();
  void writeGPIO(uint8_t value);
};
