// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Adafruit_BusIO_Register.h>
#include <Adafruit_I2CDevice.h>
#include <Adafruit_SPIDevice.h>
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <stdint.h>

// Logical register indices (scaled by 2 + port on 16-bit MCP23X17 in BANK=0 mode)
#define MCP23XXX_IODIR 0x00
#define MCP23XXX_IPOL 0x01
#define MCP23XXX_GPINTEN 0x02
#define MCP23XXX_DEFVAL 0x03
#define MCP23XXX_INTCON 0x04
#define MCP23XXX_IOCON 0x05
#define MCP23XXX_GPPU 0x06
#define MCP23XXX_INTF 0x07
#define MCP23XXX_INTCAP 0x08
#define MCP23XXX_GPIO 0x09
#define MCP23XXX_OLAT 0x0A

#define MCP23XXX_ADDR 0x20
#define MCP23XXX_SPI_ERR 0xFF
#define MCP23XXX_INT_ERR 0xFF

class Adafruit_MCP23XXX {
public:
  Adafruit_MCP23XXX();
  virtual ~Adafruit_MCP23XXX();

  bool begin_I2C(uint8_t i2c_addr = MCP23XXX_ADDR, TwoWire *wire = &Wire);
  bool begin_SPI(uint8_t cs_pin, SPIClass *theSPI = &SPI, uint8_t _hw_addr = 0x00);
  bool begin_SPI(int8_t cs_pin, int8_t sck_pin, int8_t miso_pin, int8_t mosi_pin,
                 uint8_t _hw_addr = 0x00);

  void pinMode(uint8_t pin, uint8_t mode);
  uint8_t digitalRead(uint8_t pin);
  void digitalWrite(uint8_t pin, uint8_t value);

  void setupInterrupts(bool mirroring, bool openDrain, uint8_t polarity);
  void setupInterruptPin(uint8_t pin, uint8_t mode = CHANGE);
  void disableInterruptPin(uint8_t pin);
  void clearInterrupts();
  uint8_t getLastInterruptPin();
  uint16_t getCapturedInterrupt();

protected:
  uint16_t getRegisterAddr(uint8_t baseAddress, uint8_t port = 0) const;
  bool writeReg(uint8_t baseAddress, uint8_t port, uint8_t value);
  uint8_t readReg(uint8_t baseAddress, uint8_t port);

  Adafruit_I2CDevice *i2c_dev;
  Adafruit_SPIDevice *spi_dev;
  uint8_t pinCount;
  uint8_t hw_addr;
};
