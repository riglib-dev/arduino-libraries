// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Adafruit_I2CDevice.h>
#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

#define MCP4725_I2CADDR_DEFAULT (0x62)
#define MCP4725_CMD_WRITEDAC (0x40)
#define MCP4725_CMD_WRITEDACEEPROM (0x60)

class Adafruit_MCP4725 {
public:
  Adafruit_MCP4725();
  ~Adafruit_MCP4725();

  bool begin(uint8_t i2c_address = MCP4725_I2CADDR_DEFAULT, TwoWire *wire = &Wire);
  bool setVoltage(uint16_t output, bool writeEEPROM, uint32_t dac_frequency = 400000);

private:
  Adafruit_I2CDevice *i2c_dev;
};
