// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Keyboard.h"

namespace {
constexpr uint8_t kKeyboardReportId = 0x02;
constexpr uint8_t kShiftFlag = 0x80;

#if defined(_USING_HID)
static const uint8_t kKeyboardHidDescriptor[] PROGMEM = {
  0x05, 0x01,       // Usage Page (Generic Desktop)
  0x09, 0x06,       // Usage (Keyboard)
  0xA1, 0x01,       // Collection (Application)
  0x85, kKeyboardReportId,
  0x05, 0x07,       //   Usage Page (Key Codes)
  0x19, 0xE0,       //   Usage Minimum (224)
  0x29, 0xE7,       //   Usage Maximum (231)
  0x15, 0x00,       //   Logical Minimum (0)
  0x25, 0x01,       //   Logical Maximum (1)
  0x75, 0x01,       //   Report Size (1)
  0x95, 0x08,       //   Report Count (8)
  0x81, 0x02,       //   Input (Data, Variable, Absolute) - Modifier byte
  0x95, 0x01,       //   Report Count (1)
  0x75, 0x08,       //   Report Size (8)
  0x81, 0x03,       //   Input (Constant) - Reserved byte
  0x95, 0x06,       //   Report Count (6)
  0x75, 0x08,       //   Report Size (8)
  0x15, 0x00,       //   Logical Minimum (0)
  0x25, 0x73,       //   Logical Maximum (115)
  0x05, 0x07,       //   Usage Page (Key Codes)
  0x19, 0x00,       //   Usage Minimum (0)
  0x29, 0x73,       //   Usage Maximum (115)
  0x81, 0x00,       //   Input (Data, Array) - 6 key slots
  0xC0              // End Collection
};
#endif

// USB HID Usage Tables 1.12 §10 Keyboard/Keypad Page (0x07) for US-ASCII 0x00..0x7F.
// Bit 7 (kShiftFlag) indicates Left Shift must be held.
static const uint8_t kAsciiToHid[128] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x2A, 0x2B, 0x28, 0x00, 0x00, 0x28, 0x00, 0x00, // BS, TAB, LF, CR
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x29, 0x00, 0x00, 0x00, 0x00, // ESC
  0x2C,             // ' '
  0x1E | kShiftFlag,// '!'
  0x34 | kShiftFlag,// '"'
  0x20 | kShiftFlag,// '#'
  0x21 | kShiftFlag,// '$'
  0x22 | kShiftFlag,// '%'
  0x24 | kShiftFlag,// '&'
  0x34,             // '\''
  0x26 | kShiftFlag,// '('
  0x27 | kShiftFlag,// ')'
  0x25 | kShiftFlag,// '*'
  0x2E | kShiftFlag,// '+'
  0x36,             // ','
  0x2D,             // '-'
  0x37,             // '.'
  0x38,             // '/'
  0x27, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, // '0'..'9'
  0x33 | kShiftFlag,// ':'
  0x33,             // ';'
  0x36 | kShiftFlag,// '<'
  0x2E,             // '='
  0x37 | kShiftFlag,// '>'
  0x38 | kShiftFlag,// '?'
  0x1F | kShiftFlag,// '@'
  0x04 | kShiftFlag, 0x05 | kShiftFlag, 0x06 | kShiftFlag, 0x07 | kShiftFlag, // A-D
  0x08 | kShiftFlag, 0x09 | kShiftFlag, 0x0A | kShiftFlag, 0x0B | kShiftFlag, // E-H
  0x0C | kShiftFlag, 0x0D | kShiftFlag, 0x0E | kShiftFlag, 0x0F | kShiftFlag, // I-L
  0x10 | kShiftFlag, 0x11 | kShiftFlag, 0x12 | kShiftFlag, 0x13 | kShiftFlag, // M-P
  0x14 | kShiftFlag, 0x15 | kShiftFlag, 0x16 | kShiftFlag, 0x17 | kShiftFlag, // Q-T
  0x18 | kShiftFlag, 0x19 | kShiftFlag, 0x1A | kShiftFlag, 0x1B | kShiftFlag, // U-X
  0x1C | kShiftFlag, 0x1D | kShiftFlag,                                       // Y-Z
  0x2F,             // '['
  0x31,             // '\\'
  0x30,             // ']'
  0x23 | kShiftFlag,// '^'
  0x2D | kShiftFlag,// '_'
  0x35,             // '`'
  0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, // a-h
  0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, // i-p
  0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, // q-x
  0x1C, 0x1D,                                     // y-z
  0x2F | kShiftFlag,// '{'
  0x31 | kShiftFlag,// '|'
  0x30 | kShiftFlag,// '}'
  0x35 | kShiftFlag,// '~'
  0x4C              // DEL
};

bool translateKey(uint8_t k, uint8_t &usageOut, uint8_t &modBitOut) {
  usageOut = 0;
  modBitOut = 0;
  if (k >= 0x88) {
    usageOut = (uint8_t)(k - 0x88);
    return true;
  }
  if (k >= 0x80) {
    modBitOut = (uint8_t)(1U << (k - 0x80));
    return true;
  }
  uint8_t entry = pgm_read_byte(kAsciiToHid + k);
  if (!entry) return false;
  if (entry & kShiftFlag) {
    modBitOut = 0x02; // Left Shift
    entry &= (uint8_t)(~kShiftFlag);
  }
  usageOut = entry;
  return true;
}
} // namespace

#if defined(ARDUINO_ARCH_RENESAS)
extern "C" bool tud_hid_n_ready(uint8_t instance);
static bool waitRenesasHidReady() {
  uint32_t t0 = millis();
  while (!tud_hid_n_ready(0)) {
    if ((uint32_t)(millis() - t0) >= 50U) return false;
    yield();
  }
  return true;
}
#endif

Keyboard_::Keyboard_() : _keyReport{} {
#if defined(_USING_HID)
  static HIDSubDescriptor descriptor(kKeyboardHidDescriptor, sizeof(kKeyboardHidDescriptor));
  HID().AppendDescriptor(&descriptor);
#endif
}

void Keyboard_::begin() {
#if defined(ARDUINO_ARCH_RENESAS)
  (void)waitRenesasHidReady();
#endif
}

void Keyboard_::end() {}

void Keyboard_::sendReport(KeyReport *keys) {
#if defined(_USING_HID)
#if defined(ARDUINO_ARCH_RENESAS)
  if (!waitRenesasHidReady()) return;
#endif
  HID().SendReport(kKeyboardReportId, keys, sizeof(KeyReport));
#else
  (void)keys;
#endif
}

size_t Keyboard_::press(uint8_t k) {
  uint8_t usage = 0;
  uint8_t mod = 0;
  if (!translateKey(k, usage, mod)) return 0;
  _keyReport.modifiers |= mod;
  if (usage != 0) {
    bool present = false;
    uint8_t emptySlot = 6;
    for (uint8_t i = 0; i < 6; i++) {
      if (_keyReport.keys[i] == usage) {
        present = true;
        break;
      }
      if (_keyReport.keys[i] == 0 && emptySlot == 6) emptySlot = i;
    }
    if (!present) {
      if (emptySlot >= 6) return 0;
      _keyReport.keys[emptySlot] = usage;
    }
  }
  sendReport(&_keyReport);
  return 1;
}

size_t Keyboard_::release(uint8_t k) {
  uint8_t usage = 0;
  uint8_t mod = 0;
  if (!translateKey(k, usage, mod)) return 0;
  _keyReport.modifiers &= (uint8_t)(~mod);
  if (usage != 0) {
    for (uint8_t i = 0; i < 6; i++) {
      if (_keyReport.keys[i] == usage) _keyReport.keys[i] = 0;
    }
  }
  sendReport(&_keyReport);
  return 1;
}

void Keyboard_::releaseAll() {
  _keyReport.modifiers = 0;
  _keyReport.reserved = 0;
  for (uint8_t i = 0; i < 6; i++) _keyReport.keys[i] = 0;
  sendReport(&_keyReport);
}

size_t Keyboard_::write(uint8_t k) {
  size_t p = press(k);
  release(k);
  return p;
}

size_t Keyboard_::write(const uint8_t *buffer, size_t size) {
  size_t count = 0;
  for (size_t i = 0; i < size; i++) {
    if (write(buffer[i])) count++;
  }
  return count;
}

Keyboard_ Keyboard;
