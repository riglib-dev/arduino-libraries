// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <stdint.h>
#include "avr/ServoTimers.h"

#define Servo_VERSION 2

#define MIN_PULSE_WIDTH 544
#define MAX_PULSE_WIDTH 2400
#define DEFAULT_PULSE_WIDTH 1500
#define REFRESH_INTERVAL 20000

#define SERVOS_PER_TIMER 12
#define MAX_SERVOS (_Nbr_16timers * SERVOS_PER_TIMER)
#define INVALID_SERVO 255

class Servo {
public:
  Servo();

  uint8_t attach(int pin);
  uint8_t attach(int pin, int min, int max);
  void detach();

  void write(int value);
  void writeMicroseconds(int value);
  int read();
  int readMicroseconds();
  bool attached();

private:
  uint8_t _servoIndex;
  int16_t _minUs;
  int16_t _maxUs;
};
