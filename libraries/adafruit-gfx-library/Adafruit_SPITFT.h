// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include "Adafruit_GFX.h"
#include "Adafruit_SPITFT_Macros.h"
#include <SPI.h>

class Adafruit_SPITFT : public Adafruit_GFX {
public:
  Adafruit_SPITFT(uint16_t w, uint16_t h, int16_t cs, int16_t dc, int16_t rst = -1)
      : Adafruit_GFX((int16_t)w, (int16_t)h),
        _spi(&SPI),
        _cs(cs),
        _dc(dc),
        _rst(rst),
        _freq(SPI_DEFAULT_FREQ) {}

  Adafruit_SPITFT(uint16_t w, uint16_t h, SPIClass *spiClass, int16_t cs, int16_t dc,
                  int16_t rst = -1)
      : Adafruit_GFX((int16_t)w, (int16_t)h),
        _spi(spiClass ? spiClass : &SPI),
        _cs(cs),
        _dc(dc),
        _rst(rst),
        _freq(SPI_DEFAULT_FREQ) {}

  virtual void setAddrWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h) = 0;

  void initSPI(uint32_t freq = 0, uint8_t spiMode = SPI_MODE0) {
    if (freq > 0) _freq = freq;
    _spiMode = spiMode;
    if (_cs >= 0) {
      pinMode(_cs, OUTPUT);
      digitalWrite(_cs, HIGH);
    }
    if (_dc >= 0) {
      pinMode(_dc, OUTPUT);
      digitalWrite(_dc, HIGH);
    }
    if (_rst >= 0) {
      pinMode(_rst, OUTPUT);
      digitalWrite(_rst, HIGH);
      delay(5);
      digitalWrite(_rst, LOW);
      delay(20);
      digitalWrite(_rst, HIGH);
      delay(150);
    }
    if (_spi) _spi->begin();
  }

  void startWrite() override {
    if (_spi) _spi->beginTransaction(SPISettings(_freq, MSBFIRST, _spiMode));
    if (_cs >= 0) digitalWrite(_cs, LOW);
  }

  void endWrite() override {
    if (_cs >= 0) digitalWrite(_cs, HIGH);
    if (_spi) _spi->endTransaction();
  }

  void writeCommand(uint8_t cmd) {
    if (_dc >= 0) digitalWrite(_dc, LOW);
    if (_spi) _spi->transfer(cmd);
    if (_dc >= 0) digitalWrite(_dc, HIGH);
  }

  void spiWrite(uint8_t b) {
    if (_spi) _spi->transfer(b);
  }

  void sendCommand(uint8_t commandByte, const uint8_t *dataBytes = nullptr,
                   uint8_t numDataBytes = 0) {
    startWrite();
    writeCommand(commandByte);
    for (uint8_t i = 0; i < numDataBytes; i++) spiWrite(dataBytes[i]);
    endWrite();
  }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= _width || y >= _height) return;
    startWrite();
    setAddrWindow((uint16_t)x, (uint16_t)y, 1, 1);
    spiWrite((uint8_t)(color >> 8));
    spiWrite((uint8_t)(color & 0xFF));
    endWrite();
  }

  static uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r & 0xF8U) << 8) | ((g & 0xFCU) << 3) | (b >> 3));
  }

protected:
  SPIClass *_spi;
  int16_t _cs;
  int16_t _dc;
  int16_t _rst;
  uint32_t _freq;
  uint8_t _spiMode = SPI_MODE0;
};
