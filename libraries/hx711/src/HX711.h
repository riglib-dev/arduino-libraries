// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room Avia Semiconductor HX711 24-bit bridge load-cell ADC driver.
#pragma once

#include <Arduino.h>
#include <stdint.h>

class HX711 {
public:
  HX711() : _pdSck(0), _dout(0), _gainPulses(1), _offset(0), _scale(1.0f) {}

  void begin(byte dout, byte pd_sck, byte gain = 128) {
    _dout = dout;
    _pdSck = pd_sck;
    pinMode(_pdSck, OUTPUT);
    pinMode(_dout, INPUT);
    digitalWrite(_pdSck, LOW);
    set_gain(gain);
  }

  bool is_ready() const { return digitalRead(_dout) == LOW; }

  void set_gain(byte gain = 128) {
    switch (gain) {
      case 128: _gainPulses = 1; break;
      case 64: _gainPulses = 3; break;
      case 32: _gainPulses = 2; break;
      default: _gainPulses = 1; break;
    }
    digitalWrite(_pdSck, LOW);
  }

  void wait_ready(unsigned long delay_ms = 0) {
    while (!is_ready()) {
      if (delay_ms > 0) delay(delay_ms);
      else yield();
    }
  }

  bool wait_ready_retry(int retries = 3, unsigned long delay_ms = 0) {
    for (int i = 0; i < retries; i++) {
      if (is_ready()) return true;
      if (delay_ms > 0) delay(delay_ms);
      else yield();
    }
    return is_ready();
  }

  bool wait_ready_timeout(unsigned long timeout = 1000, unsigned long delay_ms = 0) {
    unsigned long start = millis();
    while ((unsigned long)(millis() - start) < timeout) {
      if (is_ready()) return true;
      if (delay_ms > 0) delay(delay_ms);
      else yield();
    }
    return is_ready();
  }

  long read() {
    wait_ready();
    uint32_t raw = 0;
    for (uint8_t i = 0; i < 24; i++) {
      digitalWrite(_pdSck, HIGH);
      delayMicroseconds(1);
      raw = (raw << 1) | (digitalRead(_dout) ? 1UL : 0UL);
      digitalWrite(_pdSck, LOW);
      delayMicroseconds(1);
    }
    for (uint8_t i = 0; i < _gainPulses; i++) {
      digitalWrite(_pdSck, HIGH);
      delayMicroseconds(1);
      digitalWrite(_pdSck, LOW);
      delayMicroseconds(1);
    }
    if (raw & 0x800000UL) raw |= 0xFF000000UL;
    return (long)(int32_t)raw;
  }

  long read_average(byte times = 10) {
    if (times == 0) times = 1;
    int64_t sum = 0;
    for (byte i = 0; i < times; i++) {
      sum += read();
      yield();
    }
    return (long)(sum / times);
  }

  double get_value(byte times = 1) { return (double)(read_average(times) - _offset); }

  float get_units(byte times = 1) { return (float)(get_value(times) / (double)_scale); }

  void tare(byte times = 10) { set_offset(read_average(times)); }

  void set_scale(float scale = 1.0f) { _scale = (scale == 0.0f) ? 1.0f : scale; }
  float get_scale() const { return _scale; }

  void set_offset(long offset = 0) { _offset = offset; }
  long get_offset() const { return _offset; }

  void power_down() {
    digitalWrite(_pdSck, LOW);
    digitalWrite(_pdSck, HIGH);
    delayMicroseconds(70);
  }

  void power_up() { digitalWrite(_pdSck, LOW); }

private:
  byte _pdSck;
  byte _dout;
  byte _gainPulses;
  long _offset;
  float _scale;
};
