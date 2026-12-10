// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <stdint.h>
#include "util/OneWire_direct_regtype.h"

#ifndef ONEWIRE_SEARCH
#define ONEWIRE_SEARCH 1
#endif

#ifndef ONEWIRE_CRC
#define ONEWIRE_CRC 1
#endif

#ifndef ONEWIRE_CRC16
#define ONEWIRE_CRC16 1
#endif

class OneWire {
public:
  OneWire();
  explicit OneWire(uint8_t pin);

  void begin(uint8_t pin);
  uint8_t reset();
  void select(const uint8_t rom[8]);
  void skip();
  void write(uint8_t v, uint8_t power = 0);
  void write_bytes(const uint8_t *buf, uint16_t count, bool power = false);
  uint8_t read();
  void read_bytes(uint8_t *buf, uint16_t count);
  void write_bit(uint8_t v);
  uint8_t read_bit();
  void depower();

#if ONEWIRE_SEARCH
  void reset_search();
  void target_search(uint8_t family_code);
  bool search(uint8_t *newAddr, bool search_mode = true);
#endif

#if ONEWIRE_CRC
  static uint8_t crc8(const uint8_t *addr, uint8_t len);
#if ONEWIRE_CRC16
  static bool check_crc16(const uint8_t *input, uint16_t len, const uint8_t *inverted_crc,
                          uint16_t crc = 0);
  static uint16_t crc16(const uint8_t *input, uint16_t len, uint16_t crc = 0);
#endif
#endif

private:
  IO_REG_TYPE _bitmask;
  volatile IO_REG_TYPE *_baseReg;
  uint8_t _pin;
  bool _initialized;

#if ONEWIRE_SEARCH
  uint8_t _romNo[8];
  uint8_t _lastDiscrepancy;
  uint8_t _lastFamilyDiscrepancy;
  bool _lastDeviceFlag;
#endif
};
