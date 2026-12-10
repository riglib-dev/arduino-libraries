// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "OneWire.h"
#include "util/OneWire_direct_gpio.h"

OneWire::OneWire()
    : _bitmask(0),
      _baseReg(nullptr),
      _pin(0),
      _initialized(false)
#if ONEWIRE_SEARCH
      ,
      _romNo{0, 0, 0, 0, 0, 0, 0, 0},
      _lastDiscrepancy(0),
      _lastFamilyDiscrepancy(0),
      _lastDeviceFlag(false)
#endif
{}

OneWire::OneWire(uint8_t pin)
    : _bitmask(0),
      _baseReg(nullptr),
      _pin(pin),
      _initialized(false)
#if ONEWIRE_SEARCH
      ,
      _romNo{0, 0, 0, 0, 0, 0, 0, 0},
      _lastDiscrepancy(0),
      _lastFamilyDiscrepancy(0),
      _lastDeviceFlag(false)
#endif
{
  begin(pin);
}

void OneWire::begin(uint8_t pin) {
  _pin = pin;
  pinMode(pin, INPUT);
  _bitmask = PIN_TO_BITMASK(pin);
  _baseReg = PIN_TO_BASEREG(pin);
  _initialized = true;
#if ONEWIRE_SEARCH
  reset_search();
#endif
}

uint8_t OneWire::reset() {
  if (!_initialized) return 0;
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
  // Ensure ESP32 IO_MUX routes the pin to GPIO even if constructed before initArduino()
  pinMode(_pin, INPUT);
#endif
  IO_REG_TYPE mask = _bitmask;
  volatile IO_REG_TYPE *reg = _baseReg;
  uint8_t retries = 125;

  // Release bus and wait until external pull-up brings line HIGH
  noInterrupts();
  DIRECT_MODE_INPUT(reg, mask);
  interrupts();
  do {
    if (retries == 0) return 0;
    --retries;
    delayMicroseconds(2);
  } while (!DIRECT_READ(reg, mask));

  // Maxim AN126 Reset pulse: drive LOW >= 480 us
  noInterrupts();
  DIRECT_WRITE_LOW(reg, mask);
  DIRECT_MODE_OUTPUT(reg, mask);
  interrupts();
  delayMicroseconds(480);

  // Release bus and sample presence pulse at 70 us
  noInterrupts();
  DIRECT_MODE_INPUT(reg, mask);
  delayMicroseconds(70);
  uint8_t present = (uint8_t)(!DIRECT_READ(reg, mask));
  interrupts();

  // Remainder of 480 us recovery slot
  delayMicroseconds(410);
  return present;
}

void OneWire::write_bit(uint8_t v) {
  IO_REG_TYPE mask = _bitmask;
  volatile IO_REG_TYPE *reg = _baseReg;

  if (v & 1U) {
    // Write-1 slot: LOW 10 us (<= 15 us), release HIGH for 55 us (total 65 us >= 60 us)
    noInterrupts();
    DIRECT_WRITE_LOW(reg, mask);
    DIRECT_MODE_OUTPUT(reg, mask);
    delayMicroseconds(10);
    DIRECT_MODE_INPUT(reg, mask);
    interrupts();
    delayMicroseconds(55);
  } else {
    // Write-0 slot: LOW 65 us (60..120 us), release HIGH for 5 us (total 70 us >= 60 us)
    noInterrupts();
    DIRECT_WRITE_LOW(reg, mask);
    DIRECT_MODE_OUTPUT(reg, mask);
    delayMicroseconds(65);
    DIRECT_MODE_INPUT(reg, mask);
    interrupts();
    delayMicroseconds(5);
  }
}

uint8_t OneWire::read_bit() {
  IO_REG_TYPE mask = _bitmask;
  volatile IO_REG_TYPE *reg = _baseReg;

  // Read slot: LOW 3 us, release HIGH, sample at 10 us, wait 53 us recovery
  noInterrupts();
  DIRECT_WRITE_LOW(reg, mask);
  DIRECT_MODE_OUTPUT(reg, mask);
  delayMicroseconds(3);
  DIRECT_MODE_INPUT(reg, mask);
  delayMicroseconds(10);
  uint8_t r = (uint8_t)DIRECT_READ(reg, mask);
  interrupts();
  delayMicroseconds(53);
  return r;
}

void OneWire::write(uint8_t v, uint8_t power) {
  for (uint8_t bitMask = 0x01; bitMask != 0; bitMask <<= 1) {
    write_bit((v & bitMask) ? 1 : 0);
  }
  if (power) {
    noInterrupts();
    DIRECT_WRITE_HIGH(_baseReg, _bitmask);
    DIRECT_MODE_OUTPUT(_baseReg, _bitmask);
    interrupts();
  } else {
    depower();
  }
}

void OneWire::write_bytes(const uint8_t *buf, uint16_t count, bool power) {
  for (uint16_t i = 0; i < count; i++) {
    write(buf[i], (power && i + 1 == count) ? 1 : 0);
  }
}

uint8_t OneWire::read() {
  uint8_t r = 0;
  for (uint8_t bitMask = 0x01; bitMask != 0; bitMask <<= 1) {
    if (read_bit()) r |= bitMask;
  }
  return r;
}

void OneWire::read_bytes(uint8_t *buf, uint16_t count) {
  for (uint16_t i = 0; i < count; i++) {
    buf[i] = read();
  }
}

void OneWire::select(const uint8_t rom[8]) {
  write(0x55); // MATCH ROM
  for (uint8_t i = 0; i < 8; i++) write(rom[i]);
}

void OneWire::skip() {
  write(0xCC); // SKIP ROM
}

void OneWire::depower() {
  noInterrupts();
  DIRECT_MODE_INPUT(_baseReg, _bitmask);
  interrupts();
}

#if ONEWIRE_SEARCH
void OneWire::reset_search() {
  _lastDiscrepancy = 0;
  _lastDeviceFlag = false;
  _lastFamilyDiscrepancy = 0;
  for (uint8_t i = 0; i < 8; i++) _romNo[i] = 0;
}

void OneWire::target_search(uint8_t family_code) {
  _romNo[0] = family_code;
  for (uint8_t i = 1; i < 8; i++) _romNo[i] = 0;
  _lastDiscrepancy = 64;
  _lastFamilyDiscrepancy = 0;
  _lastDeviceFlag = false;
}

bool OneWire::search(uint8_t *newAddr, bool search_mode) {
  // Standard Maxim AN187 binary tree ROM search
  if (_lastDeviceFlag) return false;
  if (!reset()) {
    reset_search();
    return false;
  }

  write(search_mode ? 0xF0 : 0xEC); // SEARCH ROM or CONDITIONAL SEARCH

  uint8_t idBitNumber = 1;
  uint8_t lastZero = 0;
  uint8_t romByteNumber = 0;
  uint8_t romByteMask = 1;
  bool found = false;

  while (romByteNumber < 8) {
    uint8_t idBit = read_bit();
    uint8_t cmpIdBit = read_bit();

    if (idBit == 1 && cmpIdBit == 1) {
      // No devices responding on bus
      break;
    }

    uint8_t searchDirection = 0;
    if (idBit != cmpIdBit) {
      searchDirection = idBit;
    } else {
      if (idBitNumber < _lastDiscrepancy) {
        searchDirection = (_romNo[romByteNumber] & romByteMask) ? 1 : 0;
      } else {
        searchDirection = (idBitNumber == _lastDiscrepancy) ? 1 : 0;
      }
      if (searchDirection == 0) {
        lastZero = idBitNumber;
        if (lastZero < 9) _lastFamilyDiscrepancy = lastZero;
      }
    }

    if (searchDirection == 1) {
      _romNo[romByteNumber] |= romByteMask;
    } else {
      _romNo[romByteNumber] &= (uint8_t)(~romByteMask);
    }

    write_bit(searchDirection);
    idBitNumber++;
    romByteMask <<= 1;
    if (romByteMask == 0) {
      romByteNumber++;
      romByteMask = 1;
    }
  }

  if (idBitNumber >= 65) {
    _lastDiscrepancy = lastZero;
    if (_lastDiscrepancy == 0) _lastDeviceFlag = true;
    found = true;
  }

  if (!found || _romNo[0] == 0) {
    reset_search();
    return false;
  }

  for (uint8_t i = 0; i < 8; i++) newAddr[i] = _romNo[i];
  return true;
}
#endif

#if ONEWIRE_CRC
uint8_t OneWire::crc8(const uint8_t *addr, uint8_t len) {
  // Dallas/Maxim 8-bit CRC: polynomial x^8 + x^5 + x^4 + 1 (reflected 0x8C)
  uint8_t crc = 0;
  for (uint8_t i = 0; i < len; i++) {
    uint8_t inByte = addr[i];
    for (uint8_t b = 0; b < 8; b++) {
      uint8_t mix = (uint8_t)((crc ^ inByte) & 0x01U);
      crc >>= 1;
      if (mix) crc ^= 0x8CU;
      inByte >>= 1;
    }
  }
  return crc;
}

#if ONEWIRE_CRC16
uint16_t OneWire::crc16(const uint8_t *input, uint16_t len, uint16_t crc) {
  // CRC-16-IBM reflected polynomial 0xA001
  for (uint16_t i = 0; i < len; i++) {
    crc ^= input[i];
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 0x0001U) crc = (uint16_t)((crc >> 1) ^ 0xA001U);
      else crc >>= 1;
    }
  }
  return crc;
}

bool OneWire::check_crc16(const uint8_t *input, uint16_t len, const uint8_t *inverted_crc,
                          uint16_t crc) {
  crc = (uint16_t)(~crc16(input, len, crc));
  return (crc & 0xFFU) == inverted_crc[0] && (crc >> 8) == inverted_crc[1];
}
#endif
#endif
