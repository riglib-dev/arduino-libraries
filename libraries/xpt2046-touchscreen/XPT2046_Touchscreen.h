// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room XPT2046 4-wire resistive touch screen SPI driver.
#pragma once

#include <Arduino.h>
#include <SPI.h>

class TS_Point {
public:
  TS_Point() : x(0), y(0), z(0) {}
  TS_Point(int16_t x0, int16_t y0, int16_t z0) : x(x0), y(y0), z(z0) {}

  bool operator==(TS_Point p) const { return p.x == x && p.y == y && p.z == z; }
  bool operator!=(TS_Point p) const { return !(*this == p); }

  int16_t x;
  int16_t y;
  int16_t z;
};

class XPT2046_Touchscreen {
public:
  constexpr XPT2046_Touchscreen(uint8_t cspin, uint8_t tirq = 255)
      : _csPin(cspin),
        _tirqPin(tirq),
        _spi(&SPI),
        _rotation(1),
        _xraw(0),
        _yraw(0),
        _zraw(0),
        _msraw(0x80000000UL) {}

  bool begin(SPIClass &wspi = SPI);
  TS_Point getPoint();
  bool tirqTouched();
  bool touched();
  void readData(uint16_t *x, uint16_t *y, uint8_t *z);
  bool bufferEmpty();
  uint8_t bufferSize() const { return 1; }
  void setRotation(uint8_t n) { _rotation = n & 0x03; }

private:
  void update();
  uint16_t readChannel(uint8_t controlByte);

  uint8_t _csPin;
  uint8_t _tirqPin;
  SPIClass *_spi;
  uint8_t _rotation;
  int16_t _xraw;
  int16_t _yraw;
  int16_t _zraw;
  uint32_t _msraw;
};
