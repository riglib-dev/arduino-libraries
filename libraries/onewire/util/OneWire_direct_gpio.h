// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include "OneWire_direct_regtype.h"

#if defined(__AVR__)
#define ONEWIRE_DIRECT_AVR 1
#define PIN_TO_BASEREG(pin) (portInputRegister(digitalPinToPort(pin)))
#define PIN_TO_BITMASK(pin) (digitalPinToBitMask(pin))
#define DIRECT_READ(base, mask) (((*(base)) & (mask)) ? 1 : 0)
#define DIRECT_MODE_INPUT(base, mask) ((*((base) + 1)) &= (uint8_t)(~(mask)))
#define DIRECT_MODE_OUTPUT(base, mask) ((*((base) + 1)) |= (mask))
#define DIRECT_WRITE_LOW(base, mask) ((*((base) + 2)) &= (uint8_t)(~(mask)))
#define DIRECT_WRITE_HIGH(base, mask) ((*((base) + 2)) |= (mask))
#elif defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
#include <soc/gpio_struct.h>
#define PIN_TO_BASEREG(pin) ((volatile IO_REG_TYPE *)nullptr)
#define PIN_TO_BITMASK(pin) ((IO_REG_TYPE)(pin))
static inline uint8_t onewireEsp32Read(IO_REG_TYPE pin) {
  if (pin < 32) return (GPIO.in >> pin) & 1U;
  return (GPIO.in1.val >> (pin - 32)) & 1U;
}
static inline void onewireEsp32ModeInput(IO_REG_TYPE pin) {
  if (pin < 32) GPIO.enable_w1tc = (1UL << pin);
  else GPIO.enable1_w1tc.val = (1UL << (pin - 32));
}
static inline void onewireEsp32ModeOutput(IO_REG_TYPE pin) {
  if (pin < 32) GPIO.enable_w1ts = (1UL << pin);
  else GPIO.enable1_w1ts.val = (1UL << (pin - 32));
}
static inline void onewireEsp32WriteLow(IO_REG_TYPE pin) {
  if (pin < 32) GPIO.out_w1tc = (1UL << pin);
  else GPIO.out1_w1tc.val = (1UL << (pin - 32));
}
static inline void onewireEsp32WriteHigh(IO_REG_TYPE pin) {
  if (pin < 32) GPIO.out_w1ts = (1UL << pin);
  else GPIO.out1_w1ts.val = (1UL << (pin - 32));
}
#define DIRECT_READ(base, pin) ((void)(base), onewireEsp32Read(pin))
#define DIRECT_MODE_INPUT(base, pin) do { (void)(base); onewireEsp32ModeInput(pin); } while (0)
#define DIRECT_MODE_OUTPUT(base, pin) do { (void)(base); onewireEsp32ModeOutput(pin); } while (0)
#define DIRECT_WRITE_LOW(base, pin) do { (void)(base); onewireEsp32WriteLow(pin); } while (0)
#define DIRECT_WRITE_HIGH(base, pin) do { (void)(base); onewireEsp32WriteHigh(pin); } while (0)
#elif defined(ARDUINO_ARCH_RENESAS)
#define PIN_TO_BASEREG(pin) ((volatile IO_REG_TYPE *)(IOPORT_PRV_PORT_ADDRESS(digitalPinToPort(pin))))
#define PIN_TO_BITMASK(pin) ((IO_REG_TYPE)(digitalPinToBitMask(pin)))
#define DIRECT_READ(base, mask) ((((const volatile R_PORT0_Type *)(base))->PIDR & (uint16_t)(mask)) ? 1 : 0)
#define DIRECT_MODE_INPUT(base, mask) (((volatile R_PORT0_Type *)(base))->PDR &= (uint16_t)(~(mask)))
#define DIRECT_MODE_OUTPUT(base, mask) (((volatile R_PORT0_Type *)(base))->PDR |= (uint16_t)(mask))
#define DIRECT_WRITE_LOW(base, mask) (((volatile R_PORT0_Type *)(base))->PORR = (uint16_t)(mask))
#define DIRECT_WRITE_HIGH(base, mask) (((volatile R_PORT0_Type *)(base))->POSR = (uint16_t)(mask))
#else
#define PIN_TO_BASEREG(pin) ((volatile IO_REG_TYPE *)nullptr)
#define PIN_TO_BITMASK(pin) ((IO_REG_TYPE)(pin))
#define DIRECT_READ(base, pin) ((void)(base), (digitalRead((uint8_t)(pin)) ? 1 : 0))
#define DIRECT_MODE_INPUT(base, pin) do { (void)(base); pinMode((uint8_t)(pin), INPUT); } while (0)
#define DIRECT_MODE_OUTPUT(base, pin) do { (void)(base); pinMode((uint8_t)(pin), OUTPUT); } while (0)
#define DIRECT_WRITE_LOW(base, pin) do { (void)(base); digitalWrite((uint8_t)(pin), LOW); } while (0)
#define DIRECT_WRITE_HIGH(base, pin) do { (void)(base); digitalWrite((uint8_t)(pin), HIGH); } while (0)
#endif
