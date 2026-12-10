// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <OneWire.h>
#include <stdint.h>

// Family codes
#define DS18S20MODEL 0x10
#define DS18B20MODEL 0x28
#define DS1822MODEL 0x22
#define DS1825MODEL 0x3B
#define DS28EA00MODEL 0x42

// Error sentinel values
#define DEVICE_DISCONNECTED_C -127.0f
#define DEVICE_DISCONNECTED_F -196.6f
#define DEVICE_DISCONNECTED_RAW -7040

// Scratchpad byte indices
#define TEMP_LSB 0
#define TEMP_MSB 1
#define HIGH_ALARM_TEMP 2
#define LOW_ALARM_TEMP 3
#define CONFIGURATION 4
#define INTERNAL_BYTE 5
#define COUNT_REMAIN 6
#define COUNT_PER_C 7
#define SCRATCHPAD_CRC 8

// Configuration register resolution values
#define TEMP_9_BIT 0x1F
#define TEMP_10_BIT 0x3F
#define TEMP_11_BIT 0x5F
#define TEMP_12_BIT 0x7F

typedef uint8_t DeviceAddress[8];
typedef uint8_t ScratchPad[9];

class DallasTemperature {
public:
  DallasTemperature();
  explicit DallasTemperature(OneWire *wire);

  void setOneWire(OneWire *wire);
  void begin();

  uint8_t getDeviceCount() const { return _devices; }
  uint8_t getDS18Count() const { return _ds18Count; }

  bool validAddress(const uint8_t *deviceAddress) const;
  bool validFamily(const uint8_t *deviceAddress) const;
  bool getAddress(uint8_t *deviceAddress, uint8_t index);

  bool isConnected(const uint8_t *deviceAddress);
  bool isConnected(const uint8_t *deviceAddress, uint8_t *scratchPad);

  bool readScratchPad(const uint8_t *deviceAddress, uint8_t *scratchPad);
  void writeScratchPad(const uint8_t *deviceAddress, const uint8_t *scratchPad);

  bool readPowerSupply(const uint8_t *deviceAddress = nullptr);
  bool isParasitePowerMode() const { return _parasite; }

  uint8_t getResolution() const { return _bitResolution; }
  uint8_t getResolution(const uint8_t *deviceAddress);
  void setResolution(uint8_t newResolution);
  bool setResolution(const uint8_t *deviceAddress, uint8_t newResolution,
                     bool skipGlobalBitResolutionCalculation = false);

  void setWaitForConversion(bool flag) { _waitForConversion = flag; }
  bool getWaitForConversion() const { return _waitForConversion; }
  void setCheckForConversion(bool flag) { _checkForConversion = flag; }
  bool getCheckForConversion() const { return _checkForConversion; }
  void setAutoSaveScratchPad(bool flag) { _autoSaveScratchPad = flag; }
  bool getAutoSaveScratchPad() const { return _autoSaveScratchPad; }

  void requestTemperatures();
  bool requestTemperaturesByAddress(const uint8_t *deviceAddress);
  bool requestTemperaturesByIndex(uint8_t deviceIndex);

  int16_t getTemp(const uint8_t *deviceAddress);
  float getTempC(const uint8_t *deviceAddress);
  float getTempF(const uint8_t *deviceAddress);
  float getTempCByIndex(uint8_t deviceIndex);
  float getTempFByIndex(uint8_t deviceIndex);

  bool isConversionComplete();
  static uint16_t millisToWaitForConversion(uint8_t bitResolution);
  uint16_t millisToWaitForConversion() const { return millisToWaitForConversion(_bitResolution); }

  void setHighAlarmTemp(const uint8_t *deviceAddress, int8_t celsius);
  void setLowAlarmTemp(const uint8_t *deviceAddress, int8_t celsius);
  int8_t getHighAlarmTemp(const uint8_t *deviceAddress);
  int8_t getLowAlarmTemp(const uint8_t *deviceAddress);
  void setUserData(const uint8_t *deviceAddress, int16_t data);
  void setUserDataByIndex(uint8_t deviceIndex, int16_t data);
  int16_t getUserData(const uint8_t *deviceAddress);
  int16_t getUserDataByIndex(uint8_t deviceIndex);

  static float rawToCelsius(int16_t raw);
  static float rawToFahrenheit(int16_t raw);
  static float toFahrenheit(float celsius);
  static float toCelsius(float fahrenheit);

private:
  void blockTillConversionComplete(uint8_t bitResolution);
  int16_t calculateTemperature(const uint8_t *deviceAddress, const uint8_t *scratchPad) const;
  bool isAllZeros(const uint8_t *scratchPad) const;

  OneWire *_wire;
  bool _parasite;
  uint8_t _bitResolution;
  bool _waitForConversion;
  bool _checkForConversion;
  bool _autoSaveScratchPad;
  uint8_t _devices;
  uint8_t _ds18Count;
};
