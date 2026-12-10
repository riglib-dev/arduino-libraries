// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_BusIO_Register.h"

Adafruit_BusIO_Register::Adafruit_BusIO_Register(Adafruit_I2CDevice *i2cdevice,
                                                 uint16_t reg_addr, uint8_t width,
                                                 uint8_t byteorder, uint8_t address_width)
    : _i2cdevice(i2cdevice),
      _spidevice(nullptr),
      _genericdevice(nullptr),
      _spiregtype(ADDRBIT8_HIGH_TOREAD),
      _address(reg_addr),
      _width(width),
      _addrwidth(address_width),
      _byteorder(byteorder),
      _buffer{0, 0, 0, 0},
      _cached(0) {}

Adafruit_BusIO_Register::Adafruit_BusIO_Register(Adafruit_SPIDevice *spidevice,
                                                 uint16_t reg_addr,
                                                 Adafruit_BusIO_SPIRegType type,
                                                 uint8_t width, uint8_t byteorder,
                                                 uint8_t address_width)
    : _i2cdevice(nullptr),
      _spidevice(spidevice),
      _genericdevice(nullptr),
      _spiregtype(type),
      _address(reg_addr),
      _width(width),
      _addrwidth(address_width),
      _byteorder(byteorder),
      _buffer{0, 0, 0, 0},
      _cached(0) {}

Adafruit_BusIO_Register::Adafruit_BusIO_Register(Adafruit_I2CDevice *i2cdevice,
                                                 Adafruit_SPIDevice *spidevice,
                                                 Adafruit_BusIO_SPIRegType type,
                                                 uint16_t reg_addr, uint8_t width,
                                                 uint8_t byteorder, uint8_t address_width)
    : _i2cdevice(i2cdevice),
      _spidevice(spidevice),
      _genericdevice(nullptr),
      _spiregtype(type),
      _address(reg_addr),
      _width(width),
      _addrwidth(address_width),
      _byteorder(byteorder),
      _buffer{0, 0, 0, 0},
      _cached(0) {}

Adafruit_BusIO_Register::Adafruit_BusIO_Register(Adafruit_GenericDevice *genericdevice,
                                                 uint16_t reg_addr, uint8_t width,
                                                 uint8_t byteorder, uint8_t address_width)
    : _i2cdevice(nullptr),
      _spidevice(nullptr),
      _genericdevice(genericdevice),
      _spiregtype(ADDRBIT8_HIGH_TOREAD),
      _address(reg_addr),
      _width(width),
      _addrwidth(address_width),
      _byteorder(byteorder),
      _buffer{0, 0, 0, 0},
      _cached(0) {}

bool Adafruit_BusIO_Register::write(uint8_t *buffer, uint8_t len) {
  uint8_t addrBuf[2];
  uint8_t addrLen = _addrwidth;
  if (_i2cdevice) {
    if (_addrwidth == 1) {
      addrBuf[0] = (uint8_t)(_address & 0xFF);
    } else {
      addrBuf[0] = (uint8_t)((_address >> 8) & 0xFF);
      addrBuf[1] = (uint8_t)(_address & 0xFF);
    }
    return _i2cdevice->write(buffer, len, true, addrBuf, addrLen);
  }
  if (_spidevice) {
    if (_spiregtype == ADDRESSED_OPCODE_BIT0_LOW_TOWRITE) {
      addrBuf[0] = (uint8_t)(((_address >> 8) & 0xFE));
      addrBuf[1] = (uint8_t)(_address & 0xFF);
      addrLen = 2;
    } else if (_spiregtype == ADDRBIT8_HIGH_TOWRITE) {
      addrBuf[0] = (uint8_t)((_address & 0x7F) | 0x80);
      addrLen = 1;
    } else {
      addrBuf[0] = (uint8_t)(_address & 0x7F);
      addrLen = 1;
    }
    return _spidevice->write(buffer, len, addrBuf, addrLen);
  }
  if (_genericdevice) {
    if (_addrwidth == 1) {
      addrBuf[0] = (uint8_t)(_address & 0xFF);
    } else {
      addrBuf[0] = (uint8_t)((_address >> 8) & 0xFF);
      addrBuf[1] = (uint8_t)(_address & 0xFF);
    }
    return _genericdevice->writeRegister(addrBuf, addrLen, buffer, len);
  }
  return false;
}

bool Adafruit_BusIO_Register::write(uint32_t value, uint8_t numbytes) {
  uint8_t count = (numbytes == 0) ? _width : numbytes;
  if (count > 4) return false;
  for (uint8_t i = 0; i < count; i++) {
    if (_byteorder == LSBFIRST) {
      _buffer[i] = (uint8_t)((value >> (8U * i)) & 0xFFU);
    } else {
      _buffer[count - 1 - i] = (uint8_t)((value >> (8U * i)) & 0xFFU);
    }
  }
  return write(_buffer, count);
}

bool Adafruit_BusIO_Register::read(uint8_t *buffer, uint8_t len) {
  uint8_t addrBuf[2];
  uint8_t addrLen = _addrwidth;
  if (_i2cdevice) {
    if (_addrwidth == 1) {
      addrBuf[0] = (uint8_t)(_address & 0xFF);
    } else {
      addrBuf[0] = (uint8_t)((_address >> 8) & 0xFF);
      addrBuf[1] = (uint8_t)(_address & 0xFF);
    }
    return _i2cdevice->write_then_read(addrBuf, addrLen, buffer, len);
  }
  if (_spidevice) {
    if (_spiregtype == ADDRESSED_OPCODE_BIT0_LOW_TOWRITE) {
      addrBuf[0] = (uint8_t)(((_address >> 8) & 0xFF) | 0x01);
      addrBuf[1] = (uint8_t)(_address & 0xFF);
      addrLen = 2;
    } else if (_spiregtype == ADDRBIT8_HIGH_TOREAD) {
      addrBuf[0] = (uint8_t)((_address & 0x7F) | 0x80);
      addrLen = 1;
    } else if (_spiregtype == AD8_HIGH_TOREAD_AD7_HIGH_TOINC) {
      addrBuf[0] = (uint8_t)((_address & 0x3F) | 0x80 | (len > 1 ? 0x40 : 0x00));
      addrLen = 1;
    } else {
      addrBuf[0] = (uint8_t)(_address & 0x7F);
      addrLen = 1;
    }
    return _spidevice->write_then_read(addrBuf, addrLen, buffer, len);
  }
  if (_genericdevice) {
    if (_addrwidth == 1) {
      addrBuf[0] = (uint8_t)(_address & 0xFF);
    } else {
      addrBuf[0] = (uint8_t)((_address >> 8) & 0xFF);
      addrBuf[1] = (uint8_t)(_address & 0xFF);
    }
    return _genericdevice->readRegister(addrBuf, addrLen, buffer, len);
  }
  return false;
}

uint32_t Adafruit_BusIO_Register::read() {
  if (!read(_buffer, _width)) return 0xFFFFFFFFUL;
  uint32_t value = 0;
  for (uint8_t i = 0; i < _width; i++) {
    value <<= 8;
    if (_byteorder == LSBFIRST) {
      value |= _buffer[_width - 1 - i];
    } else {
      value |= _buffer[i];
    }
  }
  _cached = value;
  return value;
}

uint32_t Adafruit_BusIO_Register::readCached() {
  return _cached;
}

bool Adafruit_BusIO_Register::read(uint8_t *value) {
  if (!read(_buffer, 1)) return false;
  *value = _buffer[0];
  _cached = *value;
  return true;
}

bool Adafruit_BusIO_Register::read(uint16_t *value) {
  if (!read(_buffer, 2)) return false;
  if (_byteorder == LSBFIRST) {
    *value = (uint16_t)(((uint16_t)_buffer[1] << 8) | _buffer[0]);
  } else {
    *value = (uint16_t)(((uint16_t)_buffer[0] << 8) | _buffer[1]);
  }
  _cached = *value;
  return true;
}

void Adafruit_BusIO_Register::print(Stream *s) {
  if (!s) return;
  uint32_t val = read();
  s->print("0x");
  s->print(val, HEX);
}

void Adafruit_BusIO_Register::println(Stream *s) {
  print(s);
  if (s) s->println();
}

Adafruit_BusIO_RegisterBits::Adafruit_BusIO_RegisterBits(Adafruit_BusIO_Register *reg,
                                                         uint8_t bits, uint8_t shift)
    : _register(reg), _bits(bits), _shift(shift) {}

uint32_t Adafruit_BusIO_RegisterBits::read() {
  if (!_register) return 0;
  uint32_t val = _register->read();
  uint32_t mask = (_bits >= 32) ? 0xFFFFFFFFUL : ((1UL << _bits) - 1UL);
  return (val >> _shift) & mask;
}

bool Adafruit_BusIO_RegisterBits::write(uint32_t data) {
  if (!_register) return false;
  uint32_t val = _register->read();
  uint32_t mask = (_bits >= 32) ? 0xFFFFFFFFUL : ((1UL << _bits) - 1UL);
  val &= ~(mask << _shift);
  val |= (data & mask) << _shift;
  return _register->write(val);
}
