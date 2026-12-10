// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Mouse.h"

namespace {
constexpr uint8_t kMouseReportId = 0x01;

#if defined(_USING_HID)
static const uint8_t kMouseHidDescriptor[] PROGMEM = {
  0x05, 0x01,       // Usage Page (Generic Desktop)
  0x09, 0x02,       // Usage (Mouse)
  0xA1, 0x01,       // Collection (Application)
  0x09, 0x01,       //   Usage (Pointer)
  0xA1, 0x00,       //   Collection (Physical)
  0x85, kMouseReportId,
  0x05, 0x09,       //     Usage Page (Buttons)
  0x19, 0x01,       //     Usage Minimum (1)
  0x29, 0x03,       //     Usage Maximum (3)
  0x15, 0x00,       //     Logical Minimum (0)
  0x25, 0x01,       //     Logical Maximum (1)
  0x95, 0x03,       //     Report Count (3)
  0x75, 0x01,       //     Report Size (1)
  0x81, 0x02,       //     Input (Data, Variable, Absolute) - 3 buttons
  0x95, 0x01,       //     Report Count (1)
  0x75, 0x05,       //     Report Size (5)
  0x81, 0x03,       //     Input (Constant) - 5 padding bits
  0x05, 0x01,       //     Usage Page (Generic Desktop)
  0x09, 0x30,       //     Usage (X)
  0x09, 0x31,       //     Usage (Y)
  0x09, 0x38,       //     Usage (Wheel)
  0x15, 0x81,       //     Logical Minimum (-127)
  0x25, 0x7F,       //     Logical Maximum (127)
  0x75, 0x08,       //     Report Size (8)
  0x95, 0x03,       //     Report Count (3)
  0x81, 0x06,       //     Input (Data, Variable, Relative)
  0xC0,             //   End Collection (Physical)
  0xC0              // End Collection (Application)
};
#endif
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

Mouse_::Mouse_() : _buttons(0) {
#if defined(_USING_HID)
  static HIDSubDescriptor descriptor(kMouseHidDescriptor, sizeof(kMouseHidDescriptor));
  HID().AppendDescriptor(&descriptor);
#endif
}

void Mouse_::begin() {
#if defined(ARDUINO_ARCH_RENESAS)
  (void)waitRenesasHidReady();
#endif
}

void Mouse_::end() {}

void Mouse_::click(uint8_t b) {
  _buttons = b;
  move(0, 0, 0);
  _buttons = 0;
  move(0, 0, 0);
}

void Mouse_::move(signed char x, signed char y, signed char wheel) {
  uint8_t m[4];
  m[0] = _buttons;
  m[1] = (uint8_t)x;
  m[2] = (uint8_t)y;
  m[3] = (uint8_t)wheel;
#if defined(_USING_HID)
#if defined(ARDUINO_ARCH_RENESAS)
  if (!waitRenesasHidReady()) return;
#endif
  HID().SendReport(kMouseReportId, m, 4);
#else
  (void)m;
#endif
}

void Mouse_::buttons(uint8_t b) {
  if (b != _buttons) {
    _buttons = b;
    move(0, 0, 0);
  }
}

void Mouse_::press(uint8_t b) {
  buttons(_buttons | b);
}

void Mouse_::release(uint8_t b) {
  buttons((uint8_t)(_buttons & (~b)));
}

bool Mouse_::isPressed(uint8_t b) const {
  return (b & _buttons) != 0;
}

Mouse_ Mouse;
