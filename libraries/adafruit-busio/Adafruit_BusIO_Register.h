// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include "Adafruit_GenericDevice.h"
#include "Adafruit_I2CDevice.h"
#include "Adafruit_SPIDevice.h"

typedef enum _Adafruit_BusIO_SPIRegType {
  ADDRBIT8_HIGH_TOREAD = 0,
  AD8_HIGH_TOREAD_AD7_HIGH_TOINC = 1,
  ADDRBIT8_HIGH_TOWRITE = 2,
  ADDRESSED_OPCODE_BIT0_LOW_TOWRITE = 3,
} Adafruit_BusIO_SPIRegType;

class Adafruit_BusIO_Register {
public:
  Adafruit_BusIO_Register(Adafruit_I2CDevice *i2cdevice, uint16_t reg_addr,
                          uint8_t width = 1, uint8_t byteorder = LSBFIRST,
                          uint8_t address_width = 1);

  Adafruit_BusIO_Register(Adafruit_SPIDevice *spidevice, uint16_t reg_addr,
                          Adafruit_BusIO_SPIRegType type, uint8_t width = 1,
                          uint8_t byteorder = LSBFIRST, uint8_t address_width = 1);

  Adafruit_BusIO_Register(Adafruit_I2CDevice *i2cdevice, Adafruit_SPIDevice *spidevice,
                          Adafruit_BusIO_SPIRegType type, uint16_t reg_addr,
                          uint8_t width = 1, uint8_t byteorder = LSBFIRST,
                          uint8_t address_width = 1);

  Adafruit_BusIO_Register(Adafruit_GenericDevice *genericdevice, uint16_t reg_addr,
                          uint8_t width = 1, uint8_t byteorder = LSBFIRST,
                          uint8_t address_width = 1);

  bool read(uint8_t *buffer, uint8_t len);
  bool read(uint8_t *value);
  bool read(uint16_t *value);
  uint32_t read();
  uint32_t readCached();
  bool write(uint8_t *buffer, uint8_t len);
  bool write(uint32_t value, uint8_t numbytes = 0);

  uint8_t width() const { return _width; }
  void setWidth(uint8_t width) { _width = width; }
  void setAddress(uint16_t address) { _address = address; }
  void setAddressWidth(uint16_t address_width) { _addrwidth = (uint8_t)address_width; }
  void print(Stream *s = &Serial);
  void println(Stream *s = &Serial);

private:
  Adafruit_I2CDevice *_i2cdevice;
  Adafruit_SPIDevice *_spidevice;
  Adafruit_GenericDevice *_genericdevice;
  Adafruit_BusIO_SPIRegType _spiregtype;
  uint16_t _address;
  uint8_t _width;
  uint8_t _addrwidth;
  uint8_t _byteorder;
  uint8_t _buffer[4];
  uint32_t _cached;
};

class Adafruit_BusIO_RegisterBits {
public:
  Adafruit_BusIO_RegisterBits(Adafruit_BusIO_Register *reg, uint8_t bits, uint8_t shift);
  bool write(uint32_t value);
  uint32_t read();

private:
  Adafruit_BusIO_Register *_register;
  uint8_t _bits;
  uint8_t _shift;
};
