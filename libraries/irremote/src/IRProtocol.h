// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <stdint.h>

typedef enum {
  UNKNOWN = 0,
  PULSE_WIDTH,
  PULSE_DISTANCE,
  APPLE,
  DENON,
  JVC,
  LG,
  LG2,
  NEC,
  NEC2,
  ONKYO,
  PANASONIC,
  KASEIKYO,
  KASEIKYO_DENON,
  KASEIKYO_SHARP,
  KASEIKYO_JVC,
  KASEIKYO_MITSUBISHI,
  RC5,
  RC6,
  SAMSUNG,
  SAMSUNG48,
  SAMSUNGLG,
  SHARP,
  SONY
} decode_type_t;

#define IRDATA_FLAGS_EMPTY 0x00
#define IRDATA_FLAGS_IS_REPEAT 0x01
#define IRDATA_FLAGS_IS_AUTO_REPEAT 0x02
#define IRDATA_FLAGS_PARITY_FAILED 0x04
#define IRDATA_FLAGS_TOGGLE_BIT 0x08
#define IRDATA_FLAGS_EXTRA_INFO 0x10
#define IRDATA_FLAGS_WAS_OVERFLOW 0x40
#define IRDATA_FLAGS_IS_MSB_FIRST 0x80

#define DISABLE_LED_FEEDBACK false
#define ENABLE_LED_FEEDBACK true
#define USE_DEFAULT_FEEDBACK_LED_PIN 0

struct IRData {
  decode_type_t protocol;
  uint16_t address;
  uint16_t command;
  uint16_t extra;
  uint32_t decodedRawData;
  uint16_t numberOfBits;
  uint8_t flags;
};

const __FlashStringHelper *getProtocolString(decode_type_t protocol);
