// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Adafruit_SPIDevice.h>
#include <Arduino.h>
#include <SPI.h>
#include <stdint.h>

#define MCP3008_SPI_MAX (1000000)
#define MCP3008_SPI_ORDER SPI_BITORDER_MSBFIRST
#define MCP3008_SPI_MODE SPI_MODE0

class Adafruit_MCP3008 {
public:
  Adafruit_MCP3008();
  ~Adafruit_MCP3008();

  bool begin(uint8_t cs = SS, SPIClass *theSPI = &SPI);
  bool begin(uint8_t sck, uint8_t mosi, uint8_t miso, uint8_t cs);

  int readADC(uint8_t channel);
  int readADCDifference(uint8_t differential);

private:
  int spiRead(uint8_t channel, bool differential);

  Adafruit_SPIDevice *spi_dev;
};
