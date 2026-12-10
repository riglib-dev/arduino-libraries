// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <stdint.h>
#include "utility/direct_pin_read.h"
#include "utility/interrupt_config.h"
#include "utility/interrupt_pins.h"

struct Encoder_internal_state_t {
  volatile IO_REG_TYPE *pin1_register;
  volatile IO_REG_TYPE *pin2_register;
  IO_REG_TYPE pin1_bitmask;
  IO_REG_TYPE pin2_bitmask;
  uint8_t pin1;
  uint8_t pin2;
  volatile uint8_t state;
  volatile int32_t position;
};

class Encoder {
public:
  Encoder(uint8_t pin1, uint8_t pin2);
  ~Encoder();

  int32_t read();
  int32_t readAndReset();
  void write(int32_t p);

  static void update(Encoder_internal_state_t *arg);

private:
  void ensureInitialized();

  Encoder_internal_state_t _state;
  int8_t _slot1;
  int8_t _slot2;
  uint8_t _interruptsInUse;
  bool _initialized;
};
