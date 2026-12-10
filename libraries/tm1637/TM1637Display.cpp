// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "TM1637Display.h"

namespace {

constexpr uint8_t CMD_DATA_AUTO_INC = 0x40;
constexpr uint8_t CMD_SET_ADDR = 0xC0;
constexpr uint8_t CMD_DISPLAY_CTRL = 0x80;
constexpr uint8_t SEG_MINUS = SEG_G;

// 7-segment bit patterns for hexadecimal digits 0..F (bit0=A .. bit6=G)
constexpr uint8_t DIGIT_PATTERNS[16] = {
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,         // 0
  SEG_B | SEG_C,                                         // 1
  SEG_A | SEG_B | SEG_D | SEG_E | SEG_G,                 // 2
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_G,                 // 3
  SEG_B | SEG_C | SEG_F | SEG_G,                         // 4
  SEG_A | SEG_C | SEG_D | SEG_F | SEG_G,                 // 5
  SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,         // 6
  SEG_A | SEG_B | SEG_C,                                 // 7
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G, // 8
  SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G,         // 9
  SEG_A | SEG_B | SEG_C | SEG_E | SEG_F | SEG_G,         // A
  SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,                 // b
  SEG_A | SEG_D | SEG_E | SEG_F,                         // C
  SEG_B | SEG_C | SEG_D | SEG_E | SEG_G,                 // d
  SEG_A | SEG_D | SEG_E | SEG_F | SEG_G,                 // E
  SEG_A | SEG_E | SEG_F | SEG_G,                         // F
};

} // namespace

TM1637Display::TM1637Display(uint8_t pinClk, uint8_t pinDIO, unsigned int bitDelay)
    : m_pinClk(pinClk), m_pinDIO(pinDIO), m_brightness(0x0F), m_bitDelay(bitDelay) {
  // Open-drain idle state: release lines so external module pull-ups hold HIGH
  pinMode(m_pinClk, INPUT);
  pinMode(m_pinDIO, INPUT);
  digitalWrite(m_pinClk, LOW);
  digitalWrite(m_pinDIO, LOW);
}

void TM1637Display::setBrightness(uint8_t brightness, bool on) {
  m_brightness = (brightness & 0x07) | (on ? 0x08 : 0x00);
}

void TM1637Display::setSegments(const uint8_t segments[], uint8_t length, uint8_t pos) {
  if (pos >= 4) return;
  if (length > (uint8_t)(4 - pos)) length = (uint8_t)(4 - pos);

  // Command 1: Data write mode with auto-increment address
  start();
  writeByte(CMD_DATA_AUTO_INC);
  stop();

  // Command 2: Starting display register address + segment payload bytes
  start();
  writeByte((uint8_t)(CMD_SET_ADDR | (pos & 0x03)));
  for (uint8_t i = 0; i < length; i++) {
    writeByte(segments[i]);
  }
  stop();

  // Command 3: Display enable + PWM brightness
  start();
  writeByte((uint8_t)(CMD_DISPLAY_CTRL | (m_brightness & 0x0F)));
  stop();
}

void TM1637Display::clear() {
  uint8_t blank[4] = {0, 0, 0, 0};
  setSegments(blank, 4, 0);
}

void TM1637Display::showNumberDec(int num, bool leading_zero, uint8_t length, uint8_t pos) {
  showNumberDecEx(num, 0, leading_zero, length, pos);
}

void TM1637Display::showNumberDecEx(int num, uint8_t dots, bool leading_zero, uint8_t length, uint8_t pos) {
  if (num < 0) {
    showNumberBaseEx(-10, (uint16_t)(-num), dots, leading_zero, length, pos);
  } else {
    showNumberBaseEx(10, (uint16_t)num, dots, leading_zero, length, pos);
  }
}

void TM1637Display::showNumberHexEx(uint16_t num, uint8_t dots, bool leading_zero, uint8_t length, uint8_t pos) {
  showNumberBaseEx(16, num, dots, leading_zero, length, pos);
}

void TM1637Display::showNumberBaseEx(int8_t base, uint16_t num, uint8_t dots, bool leading_zero, uint8_t length, uint8_t pos) {
  bool negative = false;
  uint8_t radix = (uint8_t)(base < 0 ? -base : base);
  if (base < 0) negative = true;
  if (radix < 2 || radix > 16) radix = 10;
  if (length == 0 || length > 4) length = 4;

  uint8_t digits[4] = {0, 0, 0, 0};
  if (num == 0 && !leading_zero) {
    digits[length - 1] = encodeDigit(0);
  } else {
    uint16_t value = num;
    for (int8_t i = (int8_t)(length - 1); i >= 0; i--) {
      uint8_t d = (uint8_t)(value % radix);
      if (value == 0 && i < (int8_t)(length - 1)) {
        if (leading_zero) {
          digits[i] = encodeDigit(0);
        } else if (negative) {
          digits[i] = SEG_MINUS;
          negative = false;
        } else {
          digits[i] = 0;
        }
      } else {
        digits[i] = encodeDigit(d);
      }
      value = (uint16_t)(value / radix);
    }
    if (negative && leading_zero) {
      digits[0] = SEG_MINUS;
    }
  }

  if (dots != 0) {
    showDots(dots, digits);
  }
  setSegments(digits, length, pos);
}

uint8_t TM1637Display::encodeDigit(uint8_t digit) {
  return DIGIT_PATTERNS[digit & 0x0F];
}

void TM1637Display::showDots(uint8_t dots, uint8_t *digits) {
  for (uint8_t i = 0; i < 4; i++) {
    digits[i] |= (dots & 0x80);
    dots <<= 1;
  }
}

void TM1637Display::bitDelay() {
  delayMicroseconds(m_bitDelay);
}

void TM1637Display::start() {
  // START: DIO falls while CLK is HIGH
  pinMode(m_pinClk, INPUT);
  pinMode(m_pinDIO, INPUT);
  bitDelay();
  pinMode(m_pinDIO, OUTPUT);
  digitalWrite(m_pinDIO, LOW);
  bitDelay();
}

void TM1637Display::stop() {
  // STOP: DIO rises while CLK is HIGH
  pinMode(m_pinDIO, OUTPUT);
  digitalWrite(m_pinDIO, LOW);
  bitDelay();
  pinMode(m_pinClk, INPUT);
  bitDelay();
  pinMode(m_pinDIO, INPUT);
  bitDelay();
}

bool TM1637Display::writeByte(uint8_t b) {
  uint8_t data = b;
  // 8 data bits, LSB first
  for (uint8_t i = 0; i < 8; i++) {
    pinMode(m_pinClk, OUTPUT);
    digitalWrite(m_pinClk, LOW);
    bitDelay();

    if (data & 0x01) {
      pinMode(m_pinDIO, INPUT);
    } else {
      pinMode(m_pinDIO, OUTPUT);
      digitalWrite(m_pinDIO, LOW);
    }
    bitDelay();

    pinMode(m_pinClk, INPUT);
    bitDelay();
    data >>= 1;
  }

  // 9th clock cycle: release DIO and sample TM1637 active-low ACK
  pinMode(m_pinClk, OUTPUT);
  digitalWrite(m_pinClk, LOW);
  pinMode(m_pinDIO, INPUT);
  bitDelay();

  pinMode(m_pinClk, INPUT);
  bitDelay();
  bool ack = (digitalRead(m_pinDIO) == LOW);
  if (ack) {
    pinMode(m_pinDIO, OUTPUT);
    digitalWrite(m_pinDIO, LOW);
  }
  bitDelay();

  pinMode(m_pinClk, OUTPUT);
  digitalWrite(m_pinClk, LOW);
  bitDelay();
  return ack;
}
