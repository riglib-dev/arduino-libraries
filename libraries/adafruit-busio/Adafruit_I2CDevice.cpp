// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_I2CDevice.h"

Adafruit_I2CDevice::Adafruit_I2CDevice(uint8_t addr, TwoWire *theWire)
    : _addr(addr),
      _wire(theWire ? theWire : &Wire),
      _begun(false),
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32) || defined(ARDUINO_ARCH_RP2040)
      _maxBufferSize(128)
#else
      _maxBufferSize(32)
#endif
{}

bool Adafruit_I2CDevice::begin(bool addr_detect) {
  _wire->begin();
  _begun = true;
  if (!addr_detect) return true;
  return detected();
}

void Adafruit_I2CDevice::end() {
  _begun = false;
}

bool Adafruit_I2CDevice::detected() {
  if (!_begun) _wire->begin();
  _wire->beginTransmission(_addr);
  return _wire->endTransmission() == 0;
}

bool Adafruit_I2CDevice::write(const uint8_t *buffer, size_t len, bool stop,
                               const uint8_t *prefix_buffer, size_t prefix_len) {
  if ((len + prefix_len) > _maxBufferSize) return false;
  _wire->beginTransmission(_addr);
  if (prefix_buffer && prefix_len > 0) {
    if (_wire->write(prefix_buffer, prefix_len) != prefix_len) return false;
  }
  if (buffer && len > 0) {
    if (_wire->write(buffer, len) != len) return false;
  }
  return _wire->endTransmission(stop) == 0;
}

bool Adafruit_I2CDevice::readChunk(uint8_t *buffer, size_t len, bool stop) {
  size_t received = _wire->requestFrom((uint8_t)_addr, (uint8_t)len, (uint8_t)(stop ? 1 : 0));
  if (received != len) return false;
  for (size_t i = 0; i < len; i++) {
    int b = _wire->read();
    if (b < 0) return false;
    buffer[i] = (uint8_t)b;
  }
  return true;
}

bool Adafruit_I2CDevice::read(uint8_t *buffer, size_t len, bool stop) {
  size_t pos = 0;
  while (pos < len) {
    size_t chunk = len - pos;
    bool isLast = true;
    if (chunk > _maxBufferSize) {
      chunk = _maxBufferSize;
      isLast = false;
    }
    if (!readChunk(buffer + pos, chunk, isLast ? stop : false)) return false;
    pos += chunk;
  }
  return true;
}

bool Adafruit_I2CDevice::write_then_read(const uint8_t *write_buffer, size_t write_len,
                                         uint8_t *read_buffer, size_t read_len, bool stop) {
  if (!write(write_buffer, write_len, stop)) return false;
  return read(read_buffer, read_len, true);
}

bool Adafruit_I2CDevice::setSpeed(uint32_t desiredclk) {
  _wire->setClock(desiredclk);
  return true;
}
