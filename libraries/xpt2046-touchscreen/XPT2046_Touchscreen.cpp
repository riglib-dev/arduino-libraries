// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "XPT2046_Touchscreen.h"

namespace {
constexpr uint32_t XPT2046_SPI_HZ = 2000000UL;
constexpr int16_t Z_THRESHOLD = 400;
constexpr uint8_t CMD_READ_Z1 = 0xB1;
constexpr uint8_t CMD_READ_Z2 = 0xC1;
constexpr uint8_t CMD_READ_X = 0xD1;
constexpr uint8_t CMD_READ_Y = 0x91;
constexpr uint8_t CMD_POWER_DOWN = 0xD0;
} // namespace

bool XPT2046_Touchscreen::begin(SPIClass &wspi) {
  _spi = &wspi;
  _spi->begin();
  pinMode(_csPin, OUTPUT);
  digitalWrite(_csPin, HIGH);
  if (_tirqPin != 255) {
    pinMode(_tirqPin, INPUT);
  }
  return true;
}

uint16_t XPT2046_Touchscreen::readChannel(uint8_t controlByte) {
  _spi->transfer(controlByte);
  uint8_t hi = _spi->transfer(0x00);
  uint8_t lo = _spi->transfer(0x00);
  return (uint16_t)((((uint16_t)hi << 8) | lo) >> 3) & 0x0FFF;
}

bool XPT2046_Touchscreen::tirqTouched() {
  if (_tirqPin == 255) return true;
  return digitalRead(_tirqPin) == LOW;
}

bool XPT2046_Touchscreen::touched() {
  update();
  return _zraw >= Z_THRESHOLD;
}

bool XPT2046_Touchscreen::bufferEmpty() {
  return !touched();
}

TS_Point XPT2046_Touchscreen::getPoint() {
  update();
  return TS_Point(_xraw, _yraw, _zraw);
}

void XPT2046_Touchscreen::readData(uint16_t *x, uint16_t *y, uint8_t *z) {
  update();
  if (x) *x = (uint16_t)_xraw;
  if (y) *y = (uint16_t)_yraw;
  if (z) *z = (uint8_t)(_zraw > 255 ? 255 : (_zraw < 0 ? 0 : _zraw));
}

void XPT2046_Touchscreen::update() {
  uint32_t now = millis();
  if ((uint32_t)(now - _msraw) < 3UL) return;

  if (_tirqPin != 255 && digitalRead(_tirqPin) != LOW) {
    _zraw = 0;
    return;
  }

  _spi->beginTransaction(SPISettings(XPT2046_SPI_HZ, MSBFIRST, SPI_MODE0));
  digitalWrite(_csPin, LOW);

  uint16_t z1 = readChannel(CMD_READ_Z1);
  uint16_t z2 = readChannel(CMD_READ_Z2);
  int16_t z = (int16_t)z1 + 4095 - (int16_t)z2;
  if (z < 0) z = 0;

  uint16_t rx = 0;
  uint16_t ry = 0;
  if (z >= Z_THRESHOLD) {
    rx = readChannel(CMD_READ_X);
    ry = readChannel(CMD_READ_Y);
    _msraw = now;
  }
  // Return to power-down so PENIRQ remains armed
  _spi->transfer(CMD_POWER_DOWN);
  _spi->transfer(0x00);
  _spi->transfer(0x00);

  digitalWrite(_csPin, HIGH);
  _spi->endTransaction();

  _zraw = z;
  if (z < Z_THRESHOLD) {
    _xraw = 0;
    _yraw = 0;
    return;
  }

  switch (_rotation) {
    case 0:
      _xraw = (int16_t)(4095 - ry);
      _yraw = (int16_t)rx;
      break;
    case 1:
      _xraw = (int16_t)rx;
      _yraw = (int16_t)ry;
      break;
    case 2:
      _xraw = (int16_t)ry;
      _yraw = (int16_t)(4095 - rx);
      break;
    default:
      _xraw = (int16_t)(4095 - rx);
      _yraw = (int16_t)(4095 - ry);
      break;
  }
}
