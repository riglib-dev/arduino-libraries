// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "DHT.h"
#include <math.h>

namespace {
constexpr uint32_t PULSE_TIMEOUT = 0xFFFFFFFFUL;
constexpr uint32_t MIN_INTERVAL_MS = 2000UL;
} // namespace

DHT::DHT(uint8_t pin, uint8_t type, uint8_t /*count*/)
    : _data{0, 0, 0, 0, 0},
      _pin(pin),
      _type(type),
      _lastReadTime(0),
      _maxCycles(microsecondsToClockCycles(1000)),
      _pullTime(55),
      _lastResult(false),
      _hasRead(false) {}

void DHT::begin(uint8_t usec) {
  pinMode(_pin, INPUT_PULLUP);
  _pullTime = usec;
  _hasRead = false;
  _lastResult = false;
  _lastReadTime = millis();
}

uint32_t DHT::expectPulse(bool level) const {
  uint32_t count = 0;
  uint8_t target = level ? HIGH : LOW;
  while (digitalRead(_pin) == target) {
    if (++count >= _maxCycles) {
      return PULSE_TIMEOUT;
    }
  }
  return count;
}

bool DHT::read(bool force) {
  uint32_t now = millis();
  if (!force && _hasRead && ((uint32_t)(now - _lastReadTime) < MIN_INTERVAL_MS)) {
    return _lastResult;
  }
  _lastReadTime = now;
  _hasRead = true;

  _data[0] = _data[1] = _data[2] = _data[3] = _data[4] = 0;

  // Idle high via pull-up before host start signal
  pinMode(_pin, INPUT_PULLUP);
  delay(1);

  // Host start signal: pull DATA low (>= 18 ms for DHT11/12, >= 1.1 ms for DHT22/21)
  pinMode(_pin, OUTPUT);
  digitalWrite(_pin, LOW);
  if (_type == DHT22 || _type == DHT21) {
    delayMicroseconds(1100);
  } else {
    delay(20);
  }

  uint32_t cycles[80];
  {
    noInterrupts();

    // Release bus directly to INPUT_PULLUP so sensor detects rising edge and responds
    pinMode(_pin, INPUT_PULLUP);
    delayMicroseconds(_pullTime > 40 ? 20 : (_pullTime / 2));

    // Wait for sensor ACK: ~80 us LOW followed by ~80 us HIGH
    if (expectPulse(HIGH) == PULSE_TIMEOUT && digitalRead(_pin) == HIGH) {
      interrupts();
      _lastResult = false;
      return false;
    }
    if (expectPulse(LOW) == PULSE_TIMEOUT) {
      interrupts();
      _lastResult = false;
      return false;
    }
    if (expectPulse(HIGH) == PULSE_TIMEOUT) {
      interrupts();
      _lastResult = false;
      return false;
    }

    // Capture 40 bits (each bit: ~50 us LOW + ~28 us or ~70 us HIGH)
    for (int i = 0; i < 80; i += 2) {
      cycles[i] = expectPulse(LOW);
      cycles[i + 1] = expectPulse(HIGH);
    }

    interrupts();
  }

  // Decode 40 bits by comparing each HIGH duration against its preceding 50 us LOW reference
  for (int i = 0; i < 40; i++) {
    uint32_t lowCycles = cycles[2 * i];
    uint32_t highCycles = cycles[2 * i + 1];
    if (lowCycles == PULSE_TIMEOUT || highCycles == PULSE_TIMEOUT) {
      _lastResult = false;
      return false;
    }
    _data[i / 8] <<= 1;
    if (highCycles > lowCycles) {
      _data[i / 8] |= 1U;
    }
  }

  uint8_t checksum = (uint8_t)((_data[0] + _data[1] + _data[2] + _data[3]) & 0xFFU);
  _lastResult = (_data[4] == checksum);
  return _lastResult;
}

float DHT::readTemperature(bool S, bool force) {
  float f = NAN;
  if (read(force)) {
    switch (_type) {
      case DHT11: {
        bool neg = ((_data[2] & 0x80U) != 0) || ((_data[3] & 0x80U) != 0);
        uint8_t whole = (uint8_t)(_data[2] & 0x7FU);
        uint8_t frac = (uint8_t)(_data[3] & 0x0FU);
        f = (float)whole + (float)frac * 0.1f;
        if (neg) f = -f;
        break;
      }
      case DHT12: {
        f = (float)_data[2] + (float)(_data[3] & 0x0FU) * 0.1f;
        if (_data[3] & 0x80U) f = -f;
        break;
      }
      case DHT22:
      case DHT21: {
        uint16_t raw = (uint16_t)(((uint16_t)(_data[2] & 0x7FU) << 8) | _data[3]);
        f = (float)raw * 0.1f;
        if (_data[2] & 0x80U) f = -f;
        break;
      }
      default:
        break;
    }
    if (S && !isnan(f)) {
      f = convertCtoF(f);
    }
  }
  return f;
}

float DHT::readHumidity(bool force) {
  float f = NAN;
  if (read(force)) {
    switch (_type) {
      case DHT11:
      case DHT12:
        f = (float)_data[0] + (float)_data[1] * 0.1f;
        break;
      case DHT22:
      case DHT21: {
        uint16_t raw = (uint16_t)(((uint16_t)_data[0] << 8) | _data[1]);
        f = (float)raw * 0.1f;
        break;
      }
      default:
        break;
    }
  }
  return f;
}

float DHT::convertCtoF(float c) const {
  return c * 1.8f + 32.0f;
}

float DHT::convertFtoC(float f) const {
  return (f - 32.0f) * (5.0f / 9.0f);
}

float DHT::computeHeatIndex(bool isFahrenheit) {
  float t = readTemperature(isFahrenheit, false);
  float h = readHumidity(false);
  return computeHeatIndex(t, h, isFahrenheit);
}

float DHT::computeHeatIndex(float temperature, float percentHumidity, bool isFahrenheit) const {
  // Rothfusz / NWS Steadman heat index formula (Fahrenheit)
  float t = isFahrenheit ? temperature : convertCtoF(temperature);
  float rh = percentHumidity;
  float hi = 0.5f * (t + 61.0f + ((t - 68.0f) * 1.2f) + (rh * 0.094f));
  if (hi > 79.0f) {
    hi = -42.379f + 2.04901523f * t + 10.14333127f * rh - 0.22475541f * t * rh -
         0.00683783f * t * t - 0.05481717f * rh * rh + 0.00122874f * t * t * rh +
         0.00085282f * t * rh * rh - 0.00000199f * t * t * rh * rh;
    if (rh < 13.0f && t >= 80.0f && t <= 112.0f) {
      hi -= ((13.0f - rh) * 0.25f) * sqrtf((17.0f - fabsf(t - 95.0f)) * 0.05882f);
    } else if (rh > 85.0f && t >= 80.0f && t <= 87.0f) {
      hi += ((rh - 85.0f) * 0.1f) * ((87.0f - t) * 0.2f);
    }
  }
  return isFahrenheit ? hi : convertFtoC(hi);
}
