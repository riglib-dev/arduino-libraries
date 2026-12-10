// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <stddef.h>
#include <stdint.h>

class Adafruit_I2CDevice {
public:
  Adafruit_I2CDevice(uint8_t addr, TwoWire *theWire = &Wire);
  uint8_t address() const { return _addr; }
  bool begin(bool addr_detect = true);
  void end();
  bool detected();

  bool read(uint8_t *buffer, size_t len, bool stop = true);
  bool write(const uint8_t *buffer, size_t len, bool stop = true,
             const uint8_t *prefix_buffer = nullptr, size_t prefix_len = 0);
  bool write_then_read(const uint8_t *write_buffer, size_t write_len,
                       uint8_t *read_buffer, size_t read_len, bool stop = false);
  bool setSpeed(uint32_t desiredclk);
  size_t maxBufferSize() const { return _maxBufferSize; }

private:
  bool readChunk(uint8_t *buffer, size_t len, bool stop);

  uint8_t _addr;
  TwoWire *_wire;
  bool _begun;
  size_t _maxBufferSize;
};
