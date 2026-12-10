// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "DallasTemperature.h"

namespace {
constexpr uint8_t CMD_STARTCONVO = 0x44;
constexpr uint8_t CMD_COPYSCRATCH = 0x48;
constexpr uint8_t CMD_READSCRATCH = 0xBE;
constexpr uint8_t CMD_WRITESCRATCH = 0x4E;
constexpr uint8_t CMD_READPOWERSUPPLY = 0xB4;
} // namespace

DallasTemperature::DallasTemperature()
    : _wire(nullptr),
      _parasite(false),
      _bitResolution(9),
      _waitForConversion(true),
      _checkForConversion(true),
      _autoSaveScratchPad(true),
      _devices(0),
      _ds18Count(0) {}

DallasTemperature::DallasTemperature(OneWire *wire)
    : _wire(wire),
      _parasite(false),
      _bitResolution(9),
      _waitForConversion(true),
      _checkForConversion(true),
      _autoSaveScratchPad(true),
      _devices(0),
      _ds18Count(0) {}

void DallasTemperature::setOneWire(OneWire *wire) {
  _wire = wire;
  _devices = 0;
  _ds18Count = 0;
  _parasite = false;
  _bitResolution = 9;
}

bool DallasTemperature::validAddress(const uint8_t *deviceAddress) const {
  if (!deviceAddress) return false;
  return OneWire::crc8(const_cast<uint8_t *>(deviceAddress), 7) == deviceAddress[7];
}

bool DallasTemperature::validFamily(const uint8_t *deviceAddress) const {
  if (!deviceAddress) return false;
  switch (deviceAddress[0]) {
    case DS18S20MODEL:
    case DS18B20MODEL:
    case DS1822MODEL:
    case DS1825MODEL:
    case DS28EA00MODEL:
      return true;
    default:
      return false;
  }
}

void DallasTemperature::begin() {
  _devices = 0;
  _ds18Count = 0;
  _parasite = false;
  _bitResolution = 9;
  if (!_wire) return;

  DeviceAddress addr;
  _wire->reset_search();
  while (_wire->search(addr)) {
    if (validAddress(addr)) {
      _devices++;
      if (validFamily(addr)) {
        _ds18Count++;
        if (!_parasite && readPowerSupply(addr)) {
          _parasite = true;
        }
        uint8_t res = getResolution(addr);
        if (res > _bitResolution) _bitResolution = res;
      }
    }
  }
}

bool DallasTemperature::getAddress(uint8_t *deviceAddress, uint8_t index) {
  if (!_wire || !deviceAddress) return false;
  uint8_t depth = 0;
  _wire->reset_search();
  while (depth <= index && _wire->search(deviceAddress)) {
    if (depth == index && validAddress(deviceAddress)) return true;
    depth++;
  }
  return false;
}

bool DallasTemperature::isAllZeros(const uint8_t *scratchPad) const {
  for (uint8_t i = 0; i < 9; i++) {
    if (scratchPad[i] != 0) return false;
  }
  return true;
}

bool DallasTemperature::readScratchPad(const uint8_t *deviceAddress, uint8_t *scratchPad) {
  if (!_wire || !deviceAddress || !scratchPad) return false;
  if (_wire->reset() == 0) return false;
  _wire->select(deviceAddress);
  _wire->write(CMD_READSCRATCH);
  for (uint8_t i = 0; i < 9; i++) {
    scratchPad[i] = _wire->read();
  }
  return _wire->reset() == 1;
}

void DallasTemperature::writeScratchPad(const uint8_t *deviceAddress, const uint8_t *scratchPad) {
  if (!_wire || !deviceAddress || !scratchPad) return;
  _wire->reset();
  _wire->select(deviceAddress);
  _wire->write(CMD_WRITESCRATCH);
  _wire->write(scratchPad[HIGH_ALARM_TEMP]);
  _wire->write(scratchPad[LOW_ALARM_TEMP]);
  if (deviceAddress[0] != DS18S20MODEL) {
    _wire->write(scratchPad[CONFIGURATION]);
  }
  if (_autoSaveScratchPad) {
    _wire->reset();
    _wire->select(deviceAddress);
    _wire->write(CMD_COPYSCRATCH, _parasite ? 1 : 0);
    if (_parasite) delay(10);
  }
  _wire->reset();
}

bool DallasTemperature::isConnected(const uint8_t *deviceAddress) {
  ScratchPad scratchPad;
  return isConnected(deviceAddress, scratchPad);
}

bool DallasTemperature::isConnected(const uint8_t *deviceAddress, uint8_t *scratchPad) {
  bool ok = readScratchPad(deviceAddress, scratchPad);
  return ok && !isAllZeros(scratchPad) &&
         (OneWire::crc8(scratchPad, 8) == scratchPad[SCRATCHPAD_CRC]);
}

bool DallasTemperature::readPowerSupply(const uint8_t *deviceAddress) {
  if (!_wire) return false;
  if (_wire->reset() == 0) return false;
  if (deviceAddress == nullptr) {
    _wire->skip();
  } else {
    _wire->select(deviceAddress);
  }
  _wire->write(CMD_READPOWERSUPPLY);
  bool parasite = (_wire->read_bit() == 0);
  _wire->reset();
  return parasite;
}

uint8_t DallasTemperature::getResolution(const uint8_t *deviceAddress) {
  if (!deviceAddress) return 9;
  if (deviceAddress[0] == DS18S20MODEL) return 12;
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return 0;
  switch (scratchPad[CONFIGURATION] & 0x60U) {
    case 0x60: return 12;
    case 0x40: return 11;
    case 0x20: return 10;
    default: return 9;
  }
}

void DallasTemperature::setResolution(uint8_t newResolution) {
  if (!_wire) return;
  uint8_t res = (newResolution < 9) ? 9 : ((newResolution > 12) ? 12 : newResolution);
  _bitResolution = res;
  DeviceAddress addr;
  _wire->reset_search();
  while (_wire->search(addr)) {
    if (validAddress(addr) && validFamily(addr)) {
      setResolution(addr, res, true);
    }
  }
}

bool DallasTemperature::setResolution(const uint8_t *deviceAddress, uint8_t newResolution,
                                      bool skipGlobalBitResolutionCalculation) {
  if (!deviceAddress) return false;
  if (deviceAddress[0] == DS18S20MODEL) return true;
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return false;

  uint8_t res = (newResolution < 9) ? 9 : ((newResolution > 12) ? 12 : newResolution);
  uint8_t cfg = TEMP_12_BIT;
  if (res == 9) cfg = TEMP_9_BIT;
  else if (res == 10) cfg = TEMP_10_BIT;
  else if (res == 11) cfg = TEMP_11_BIT;

  if ((scratchPad[CONFIGURATION] & 0x60U) != (cfg & 0x60U)) {
    scratchPad[CONFIGURATION] = cfg;
    writeScratchPad(deviceAddress, scratchPad);
  }
  if (!skipGlobalBitResolutionCalculation) {
    if (res > _bitResolution) _bitResolution = res;
  }
  return true;
}

uint16_t DallasTemperature::millisToWaitForConversion(uint8_t bitResolution) {
  switch (bitResolution) {
    case 9: return 94;
    case 10: return 188;
    case 11: return 375;
    default: return 750;
  }
}

bool DallasTemperature::isConversionComplete() {
  if (!_wire) return true;
  return _wire->read_bit() == 1;
}

void DallasTemperature::blockTillConversionComplete(uint8_t bitResolution) {
  uint16_t delms = millisToWaitForConversion(bitResolution);
  if (_checkForConversion && !_parasite) {
    uint32_t start = millis();
    while (!isConversionComplete() && ((uint32_t)(millis() - start) < delms)) {}
  } else {
    delay(delms);
  }
}

void DallasTemperature::requestTemperatures() {
  if (!_wire) return;
  _wire->reset();
  _wire->skip();
  _wire->write(CMD_STARTCONVO, _parasite ? 1 : 0);
  if (_waitForConversion) {
    blockTillConversionComplete(_bitResolution);
  }
}

bool DallasTemperature::requestTemperaturesByAddress(const uint8_t *deviceAddress) {
  if (!_wire || !deviceAddress) return false;
  uint8_t res = getResolution(deviceAddress);
  if (res == 0) return false;
  _wire->reset();
  _wire->select(deviceAddress);
  _wire->write(CMD_STARTCONVO, _parasite ? 1 : 0);
  if (_waitForConversion) {
    blockTillConversionComplete(res);
  }
  return true;
}

bool DallasTemperature::requestTemperaturesByIndex(uint8_t deviceIndex) {
  DeviceAddress addr;
  if (!getAddress(addr, deviceIndex)) return false;
  return requestTemperaturesByAddress(addr);
}

int16_t DallasTemperature::calculateTemperature(const uint8_t *deviceAddress,
                                                const uint8_t *scratchPad) const {
  int16_t raw = (int16_t)(((uint16_t)scratchPad[TEMP_MSB] << 8) | scratchPad[TEMP_LSB]);
  if (deviceAddress[0] == DS18S20MODEL) {
    raw = (int16_t)(raw << 3);
    if (scratchPad[COUNT_PER_C] == 0x10) {
      raw = (int16_t)((raw & 0xFFF0) + 12 - scratchPad[COUNT_REMAIN]);
    }
    return (int16_t)(raw << 3);
  }
  uint8_t cfg = scratchPad[CONFIGURATION] & 0x60U;
  if (cfg == 0x00) raw &= ~0x0007;      // 9-bit
  else if (cfg == 0x20) raw &= ~0x0003; // 10-bit
  else if (cfg == 0x40) raw &= ~0x0001; // 11-bit
  // Convert 1/16 C to 1/128 C fixed-point units
  return (int16_t)(raw << 3);
}

int16_t DallasTemperature::getTemp(const uint8_t *deviceAddress) {
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return DEVICE_DISCONNECTED_RAW;
  return calculateTemperature(deviceAddress, scratchPad);
}

float DallasTemperature::getTempC(const uint8_t *deviceAddress) {
  return rawToCelsius(getTemp(deviceAddress));
}

float DallasTemperature::getTempF(const uint8_t *deviceAddress) {
  return rawToFahrenheit(getTemp(deviceAddress));
}

float DallasTemperature::getTempCByIndex(uint8_t deviceIndex) {
  DeviceAddress addr;
  if (!getAddress(addr, deviceIndex)) return DEVICE_DISCONNECTED_C;
  return getTempC(addr);
}

float DallasTemperature::getTempFByIndex(uint8_t deviceIndex) {
  DeviceAddress addr;
  if (!getAddress(addr, deviceIndex)) return DEVICE_DISCONNECTED_F;
  return getTempF(addr);
}

void DallasTemperature::setHighAlarmTemp(const uint8_t *deviceAddress, int8_t celsius) {
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return;
  if (celsius > 125) celsius = 125;
  else if (celsius < -55) celsius = -55;
  scratchPad[HIGH_ALARM_TEMP] = (uint8_t)celsius;
  writeScratchPad(deviceAddress, scratchPad);
}

void DallasTemperature::setLowAlarmTemp(const uint8_t *deviceAddress, int8_t celsius) {
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return;
  if (celsius > 125) celsius = 125;
  else if (celsius < -55) celsius = -55;
  scratchPad[LOW_ALARM_TEMP] = (uint8_t)celsius;
  writeScratchPad(deviceAddress, scratchPad);
}

int8_t DallasTemperature::getHighAlarmTemp(const uint8_t *deviceAddress) {
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return (int8_t)DEVICE_DISCONNECTED_C;
  return (int8_t)scratchPad[HIGH_ALARM_TEMP];
}

int8_t DallasTemperature::getLowAlarmTemp(const uint8_t *deviceAddress) {
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return (int8_t)DEVICE_DISCONNECTED_C;
  return (int8_t)scratchPad[LOW_ALARM_TEMP];
}

void DallasTemperature::setUserData(const uint8_t *deviceAddress, int16_t data) {
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return;
  scratchPad[HIGH_ALARM_TEMP] = (uint8_t)(data >> 8);
  scratchPad[LOW_ALARM_TEMP] = (uint8_t)(data & 0xFF);
  writeScratchPad(deviceAddress, scratchPad);
}

void DallasTemperature::setUserDataByIndex(uint8_t deviceIndex, int16_t data) {
  DeviceAddress addr;
  if (getAddress(addr, deviceIndex)) setUserData(addr, data);
}

int16_t DallasTemperature::getUserData(const uint8_t *deviceAddress) {
  ScratchPad scratchPad;
  if (!isConnected(deviceAddress, scratchPad)) return DEVICE_DISCONNECTED_RAW;
  return (int16_t)(((uint16_t)scratchPad[HIGH_ALARM_TEMP] << 8) | scratchPad[LOW_ALARM_TEMP]);
}

int16_t DallasTemperature::getUserDataByIndex(uint8_t deviceIndex) {
  DeviceAddress addr;
  if (!getAddress(addr, deviceIndex)) return DEVICE_DISCONNECTED_RAW;
  return getUserData(addr);
}

float DallasTemperature::rawToCelsius(int16_t raw) {
  if (raw <= DEVICE_DISCONNECTED_RAW) return DEVICE_DISCONNECTED_C;
  return (float)raw * 0.0078125f;
}

float DallasTemperature::rawToFahrenheit(int16_t raw) {
  if (raw <= DEVICE_DISCONNECTED_RAW) return DEVICE_DISCONNECTED_F;
  return ((float)raw * 0.0140625f) + 32.0f;
}

float DallasTemperature::toFahrenheit(float celsius) {
  return (celsius * 1.8f) + 32.0f;
}

float DallasTemperature::toCelsius(float fahrenheit) {
  return (fahrenheit - 32.0f) * 0.555555556f;
}
