/*
 * Riglib Clean-Room MIT Implementation of Adafruit_MPR121
 * Written independently from the NXP MPR121 capacitive touch controller datasheet.
 */
#ifndef RIGLIB_ADAFRUIT_MPR121_H
#define RIGLIB_ADAFRUIT_MPR121_H

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

#define MPR121_I2CADDR_DEFAULT 0x5A
#define MPR121_TOUCH_THRESHOLD_DEFAULT 12
#define MPR121_RELEASE_THRESHOLD_DEFAULT 6

enum {
  MPR121_TOUCHSTATUS_L = 0x00,
  MPR121_TOUCHSTATUS_H = 0x01,
  MPR121_FILTDATA_0L = 0x04,
  MPR121_FILTDATA_0H = 0x05,
  MPR121_BASELINE_0 = 0x1E,
  MPR121_MHDR = 0x2B,
  MPR121_NHDR = 0x2C,
  MPR121_NCLR = 0x2D,
  MPR121_FDLR = 0x2E,
  MPR121_MHDF = 0x2F,
  MPR121_NHDF = 0x30,
  MPR121_NCLF = 0x31,
  MPR121_FDLF = 0x32,
  MPR121_NHDT = 0x33,
  MPR121_NCLT = 0x34,
  MPR121_FDLT = 0x35,
  MPR121_TOUCHTH_0 = 0x41,
  MPR121_RELEASETH_0 = 0x42,
  MPR121_DEBOUNCE = 0x5B,
  MPR121_CONFIG1 = 0x5C,
  MPR121_CONFIG2 = 0x5D,
  MPR121_CHARGECURR_0 = 0x5F,
  MPR121_CHARGETIME_1 = 0x6C,
  MPR121_ECR = 0x5E,
  MPR121_AUTOCONFIG0 = 0x7B,
  MPR121_AUTOCONFIG1 = 0x7C,
  MPR121_UPLIMIT = 0x7D,
  MPR121_LOWLIMIT = 0x7E,
  MPR121_TARGETLIMIT = 0x7F,
  MPR121_SOFTRESET = 0x80
};

class Adafruit_MPR121 {
public:
  Adafruit_MPR121() : _wire(&Wire), _addr(MPR121_I2CADDR_DEFAULT) {}

  bool begin(uint8_t i2caddr = MPR121_I2CADDR_DEFAULT, TwoWire *theWire = &Wire,
             uint8_t touchThreshold = MPR121_TOUCH_THRESHOLD_DEFAULT,
             uint8_t releaseThreshold = MPR121_RELEASE_THRESHOLD_DEFAULT,
             bool autoconfig = false) {
    _addr = i2caddr;
    _wire = theWire ? theWire : &Wire;
    _wire->begin();

    // Probe device presence on I2C bus.
    _wire->beginTransmission(_addr);
    if (_wire->endTransmission() != 0) {
      return false;
    }

    // Soft reset into stop mode.
    writeRegister(MPR121_SOFTRESET, 0x63);
    delay(1);
    writeRegister(MPR121_ECR, 0x00);

    // Baseline filter defaults per NXP AN3891.
    writeRegister(MPR121_MHDR, 0x01);
    writeRegister(MPR121_NHDR, 0x01);
    writeRegister(MPR121_NCLR, 0x0E);
    writeRegister(MPR121_FDLR, 0x00);

    writeRegister(MPR121_MHDF, 0x01);
    writeRegister(MPR121_NHDF, 0x05);
    writeRegister(MPR121_NCLF, 0x01);
    writeRegister(MPR121_FDLF, 0x00);

    writeRegister(MPR121_NHDT, 0x00);
    writeRegister(MPR121_NCLT, 0x00);
    writeRegister(MPR121_FDLT, 0x00);

    setThresholds(touchThreshold, releaseThreshold);

    writeRegister(MPR121_DEBOUNCE, 0x00);
    writeRegister(MPR121_CONFIG1, 0x10);
    writeRegister(MPR121_CONFIG2, 0x20);

    if (autoconfig) {
      writeRegister(MPR121_AUTOCONFIG0, 0x0B);
      writeRegister(MPR121_UPLIMIT, 200);
      writeRegister(MPR121_TARGETLIMIT, 180);
      writeRegister(MPR121_LOWLIMIT, 130);
    }

    // Enter run mode: baseline tracking enabled (CL=10) + all 12 electrodes active.
    const uint8_t ecrSetting = 0x8F;
    writeRegister(MPR121_ECR, ecrSetting);
    return readRegister8(MPR121_ECR) == ecrSetting;
  }

  void setThresholds(uint8_t touch, uint8_t release) {
    for (uint8_t i = 0; i < 12; ++i) {
      writeRegister((uint8_t)(MPR121_TOUCHTH_0 + (2U * i)), touch);
      writeRegister((uint8_t)(MPR121_RELEASETH_0 + (2U * i)), release);
    }
  }

  void setThreshholds(uint8_t touch, uint8_t release) {
    setThresholds(touch, release);
  }

  uint16_t touched() {
    uint16_t raw = readRegister16(MPR121_TOUCHSTATUS_L);
    return raw & 0x0FFFU;
  }

  uint16_t filteredData(uint8_t t) {
    if (t >= 12) return 0;
    return readRegister16((uint8_t)(MPR121_FILTDATA_0L + (t * 2U)));
  }

  uint16_t baselineData(uint8_t t) {
    if (t >= 12) return 0;
    uint16_t bl = (uint16_t)readRegister8((uint8_t)(MPR121_BASELINE_0 + t));
    return (uint16_t)(bl << 2);
  }

  uint8_t readRegister8(uint8_t reg) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) {
      return 0;
    }
    if (_wire->requestFrom(_addr, (uint8_t)1) < 1) {
      return 0;
    }
    return (uint8_t)_wire->read();
  }

  uint16_t readRegister16(uint8_t reg) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) {
      return 0;
    }
    if (_wire->requestFrom(_addr, (uint8_t)2) < 2) {
      return 0;
    }
    uint16_t lo = (uint16_t)_wire->read();
    uint16_t hi = (uint16_t)_wire->read();
    return (uint16_t)((hi << 8) | lo);
  }

  void writeRegister(uint8_t reg, uint8_t value) {
    uint8_t prevEcr = 0;
    bool needStop = (reg != MPR121_ECR && reg != MPR121_SOFTRESET);
    if (needStop) {
      prevEcr = readRegister8(MPR121_ECR);
      if (prevEcr != 0) {
        _wire->beginTransmission(_addr);
        _wire->write((uint8_t)MPR121_ECR);
        _wire->write((uint8_t)0x00);
        _wire->endTransmission();
      }
    }
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->write(value);
    _wire->endTransmission();
    if (needStop && prevEcr != 0) {
      _wire->beginTransmission(_addr);
      _wire->write((uint8_t)MPR121_ECR);
      _wire->write(prevEcr);
      _wire->endTransmission();
    }
  }

private:
  TwoWire *_wire;
  uint8_t _addr;
};

#endif
