// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_MCP4725.h"

Adafruit_MCP4725::Adafruit_MCP4725() : i2c_dev(nullptr) {}

Adafruit_MCP4725::~Adafruit_MCP4725() {
  if (i2c_dev) {
    delete i2c_dev;
    i2c_dev = nullptr;
  }
}

bool Adafruit_MCP4725::begin(uint8_t i2c_address, TwoWire *wire) {
  if (i2c_dev) {
    delete i2c_dev;
    i2c_dev = nullptr;
  }
  i2c_dev = new Adafruit_I2CDevice(i2c_address, wire);
  if (!i2c_dev) return false;
  return i2c_dev->begin();
}

bool Adafruit_MCP4725::setVoltage(uint16_t output, bool writeEEPROM, uint32_t dac_frequency) {
  if (!i2c_dev) return false;
  uint16_t code = output & 0x0FFFU;
  uint8_t packet[3];
  packet[0] = writeEEPROM ? MCP4725_CMD_WRITEDACEEPROM : MCP4725_CMD_WRITEDAC;
  packet[1] = (uint8_t)(code >> 4);
  packet[2] = (uint8_t)((code & 0x0FU) << 4);

  i2c_dev->setSpeed(dac_frequency);
  bool ok = i2c_dev->write(packet, sizeof(packet));
  i2c_dev->setSpeed(100000);
  return ok;
}
