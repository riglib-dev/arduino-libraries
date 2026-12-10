// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <stdint.h>

static const uint8_t DHT11 = 11;
static const uint8_t DHT12 = 12;
static const uint8_t DHT22 = 22;
static const uint8_t DHT21 = 21;
static const uint8_t AM2301 = 21;

class DHT {
public:
  DHT(uint8_t pin, uint8_t type, uint8_t count = 6);

  void begin(uint8_t usec = 55);
  float readTemperature(bool S = false, bool force = false);
  float convertCtoF(float c) const;
  float convertFtoC(float f) const;
  float computeHeatIndex(bool isFahrenheit = true);
  float computeHeatIndex(float temperature, float percentHumidity, bool isFahrenheit = true) const;
  float readHumidity(bool force = false);
  bool read(bool force = false);

private:
  uint32_t expectPulse(bool level) const;

  uint8_t _data[5];
  uint8_t _pin;
  uint8_t _type;
  uint32_t _lastReadTime;
  uint32_t _maxCycles;
  uint8_t _pullTime;
  bool _lastResult;
  bool _hasRead;
};
