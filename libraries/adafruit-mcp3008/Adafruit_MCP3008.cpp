// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_MCP3008.h"

Adafruit_MCP3008::Adafruit_MCP3008() : spi_dev(nullptr) {}

Adafruit_MCP3008::~Adafruit_MCP3008() {
  if (spi_dev) {
    delete spi_dev;
    spi_dev = nullptr;
  }
}

bool Adafruit_MCP3008::begin(uint8_t cs, SPIClass *theSPI) {
  if (spi_dev) {
    delete spi_dev;
    spi_dev = nullptr;
  }
  spi_dev = new Adafruit_SPIDevice((int8_t)cs, MCP3008_SPI_MAX, MCP3008_SPI_ORDER,
                                   MCP3008_SPI_MODE, theSPI);
  if (!spi_dev) return false;
  return spi_dev->begin();
}

bool Adafruit_MCP3008::begin(uint8_t sck, uint8_t mosi, uint8_t miso, uint8_t cs) {
  if (spi_dev) {
    delete spi_dev;
    spi_dev = nullptr;
  }
  spi_dev = new Adafruit_SPIDevice((int8_t)cs, (int8_t)sck, (int8_t)miso, (int8_t)mosi,
                                   MCP3008_SPI_MAX, MCP3008_SPI_ORDER, MCP3008_SPI_MODE);
  if (!spi_dev) return false;
  return spi_dev->begin();
}

int Adafruit_MCP3008::readADC(uint8_t channel) {
  if (channel > 7) return -1;
  return spiRead(channel, false);
}

int Adafruit_MCP3008::readADCDifference(uint8_t differential) {
  if (differential > 7) return -1;
  return spiRead(differential, true);
}

int Adafruit_MCP3008::spiRead(uint8_t channel, bool differential) {
  if (!spi_dev) return -1;
  // Microchip DS21295D Fig 6-1: 24-bit SPI transfer
  // Byte 0: 0x01 (start bit)
  // Byte 1: [SGL/DIFF (bit7)] [D2 D1 D0 (bits 6..4)] [0 0 0 0]
  // Byte 2: 0x00 -> response bits B9..B8 in rx[1][1:0], B7..B0 in rx[2]
  uint8_t buf[3];
  buf[0] = 0x01;
  buf[1] = (uint8_t)((differential ? 0x00U : 0x80U) | ((channel & 0x07U) << 4));
  buf[2] = 0x00;
  spi_dev->write_and_read(buf, sizeof(buf));
  return (int)(((uint16_t)(buf[1] & 0x03U) << 8) | buf[2]);
}
