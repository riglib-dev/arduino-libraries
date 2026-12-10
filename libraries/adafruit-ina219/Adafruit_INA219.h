// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room TI INA219 I2C bidirectional current/voltage/power monitor driver.
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

#define INA219_ADDRESS (0x40)

class Adafruit_INA219 {
public:
  explicit Adafruit_INA219(uint8_t addr = INA219_ADDRESS) : _addr(addr) {}

  bool begin(TwoWire *theWire = &Wire) {
    _wire = theWire ? theWire : &Wire;
    _wire->begin();
    _wire->beginTransmission(_addr);
    if (_wire->endTransmission() != 0) {
      _success = false;
      return false;
    }
    setCalibration_32V_2A();
    _success = true;
    return true;
  }

  void setCalibration_32V_2A() {
    _calValue = 4096;
    _currentDivider_mA = 10.0f;
    _powerMultiplier_mW = 2.0f;
    writeReg16(0x05, _calValue);
    // 32V bus range, +/-320mV shunt (gain /8), 12-bit bus & shunt, continuous
    writeReg16(0x00, 0x399F);
  }

  void setCalibration_32V_1A() {
    _calValue = 10240;
    _currentDivider_mA = 25.0f;
    _powerMultiplier_mW = 0.8f;
    writeReg16(0x05, _calValue);
    writeReg16(0x00, 0x399F);
  }

  void setCalibration_16V_400mA() {
    _calValue = 8192;
    _currentDivider_mA = 20.0f;
    _powerMultiplier_mW = 1.0f;
    writeReg16(0x05, _calValue);
    // 16V bus range, +/-40mV shunt (gain /1), 12-bit bus & shunt, continuous
    writeReg16(0x00, 0x019F);
  }

  int16_t getBusVoltage_raw() {
    uint16_t raw = readReg16(0x02);
    return (int16_t)((raw >> 3) * 4);
  }

  int16_t getShuntVoltage_raw() { return (int16_t)readReg16(0x01); }

  int16_t getCurrent_raw() {
    writeReg16(0x05, _calValue);
    return (int16_t)readReg16(0x04);
  }

  int16_t getPower_raw() {
    writeReg16(0x05, _calValue);
    return (int16_t)readReg16(0x03);
  }

  float getShuntVoltage_mV() { return (float)getShuntVoltage_raw() * 0.01f; }
  float getBusVoltage_V() { return (float)getBusVoltage_raw() * 0.001f; }
  float getCurrent_mA() { return (float)getCurrent_raw() / _currentDivider_mA; }
  float getPower_mW() { return (float)(uint16_t)getPower_raw() * _powerMultiplier_mW; }

  void powerSave(bool on) {
    uint16_t cfg = readReg16(0x00);
    if (on) cfg &= (uint16_t)~0x0007U;
    else cfg |= 0x0007U;
    writeReg16(0x00, cfg);
  }

  bool success() const { return _success; }

private:
  void writeReg16(uint8_t reg, uint16_t value) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->write((uint8_t)(value >> 8));
    _wire->write((uint8_t)(value & 0xFF));
    _success = (_wire->endTransmission() == 0);
  }

  uint16_t readReg16(uint8_t reg) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission() != 0) {
      _success = false;
      return 0;
    }
    if (_wire->requestFrom((int)_addr, 2) < 2) {
      _success = false;
      return 0;
    }
    _success = true;
    uint8_t hi = (uint8_t)_wire->read();
    uint8_t lo = (uint8_t)_wire->read();
    return (uint16_t)(((uint16_t)hi << 8) | lo);
  }

  TwoWire *_wire = &Wire;
  uint8_t _addr = INA219_ADDRESS;
  uint16_t _calValue = 4096;
  float _currentDivider_mA = 10.0f;
  float _powerMultiplier_mW = 2.0f;
  bool _success = false;
};
