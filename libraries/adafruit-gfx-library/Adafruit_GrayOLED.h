// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Adafruit_I2CDevice.h>
#include <Adafruit_SPIDevice.h>
#include "Adafruit_GFX.h"

#define MONOOLED_BLACK 0
#define MONOOLED_WHITE 1
#define MONOOLED_INVERSE 2

class Adafruit_GrayOLED : public Adafruit_GFX {
public:
  Adafruit_GrayOLED(uint8_t bpp, uint16_t w, uint16_t h, TwoWire *twi = &Wire, int16_t rst_pin = -1,
                    uint32_t preclk = 400000, uint32_t postclk = 100000)
      : Adafruit_GFX((int16_t)w, (int16_t)h),
        _bpp(bpp),
        _twi(twi),
        _rstPin(rst_pin),
        _preClk(preclk),
        _postClk(postclk),
        i2c_dev(nullptr),
        spi_dev(nullptr) {}

  ~Adafruit_GrayOLED() {
    if (i2c_dev) delete i2c_dev;
    if (spi_dev) delete spi_dev;
  }

  void drawPixel(int16_t /*x*/, int16_t /*y*/, uint16_t /*color*/) override {}

protected:
  uint8_t _bpp;
  TwoWire *_twi;
  int16_t _rstPin;
  uint32_t _preClk;
  uint32_t _postClk;
  Adafruit_I2CDevice *i2c_dev;
  Adafruit_SPIDevice *spi_dev;
};
