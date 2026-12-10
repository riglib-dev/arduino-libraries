// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <stdint.h>

#if defined(__AVR__)
#define IO_REG_TYPE uint8_t
#define PIN_TO_BASEREG(pin) (portInputRegister(digitalPinToPort(pin)))
#define PIN_TO_BITMASK(pin) (digitalPinToBitMask(pin))
#define DIRECT_PIN_READ(base, mask) (((*(base)) & (mask)) ? 1 : 0)
#elif defined(ARDUINO_ARCH_RP2040)
#define IO_REG_TYPE uint32_t
#define PIN_TO_BASEREG(pin) ((volatile uint32_t *)(0xD0000004UL))
#define PIN_TO_BITMASK(pin) (1UL << (pin))
#define DIRECT_PIN_READ(base, mask) (((*(base)) & (mask)) ? 1 : 0)
#else
#define IO_REG_TYPE uint32_t
#define PIN_TO_BASEREG(pin) ((volatile uint32_t *)nullptr)
#define PIN_TO_BITMASK(pin) ((uint32_t)(pin))
#define DIRECT_PIN_READ(base, pin) (digitalRead((uint8_t)(pin)) ? 1 : 0)
#endif
