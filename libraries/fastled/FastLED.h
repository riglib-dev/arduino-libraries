// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room FastLED-compatible WS2812B/WS2811/SK6812/NeoPixel LED driver.
#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum EOrder {
  RGB = 0012,
  RBG = 0021,
  GRB = 0102,
  GBR = 0120,
  BRG = 0201,
  BGR = 0210
};

inline uint8_t scale8(uint8_t i, uint8_t scale) {
  return (uint8_t)(((uint16_t)i * (uint16_t)scale) >> 8);
}

inline uint8_t scale8_video(uint8_t i, uint8_t scale) {
  return (uint8_t)((((uint16_t)i * (uint16_t)scale) >> 8) + ((i && scale) ? 1U : 0U));
}

inline uint8_t qadd8(uint8_t a, uint8_t b) {
  uint16_t s = (uint16_t)a + (uint16_t)b;
  return s > 255U ? 255U : (uint8_t)s;
}

inline uint8_t qsub8(uint8_t a, uint8_t b) {
  return a > b ? (uint8_t)(a - b) : 0U;
}

struct CHSV {
  uint8_t h;
  uint8_t s;
  uint8_t v;

  CHSV() : h(0), s(0), v(0) {}
  CHSV(uint8_t ih, uint8_t is, uint8_t iv) : h(ih), s(is), v(iv) {}
};

struct CRGB {
  union {
    struct {
      uint8_t r;
      uint8_t g;
      uint8_t b;
    };
    uint8_t raw[3];
  };

  enum HTMLColorCode : uint32_t {
    Black = 0x000000,
    White = 0xFFFFFF,
    Red = 0xFF0000,
    Green = 0x008000,
    Lime = 0x00FF00,
    Blue = 0x0000FF,
    Yellow = 0xFFFF00,
    Cyan = 0x00FFFF,
    Aqua = 0x00FFFF,
    Magenta = 0xFF00FF,
    Orange = 0xFFA500,
    Purple = 0x800080,
    Gold = 0xFFD700,
    Pink = 0xFFC0CB,
    Teal = 0x008080,
    Indigo = 0x4B0082,
    Violet = 0xEE82EE,
    Crimson = 0xDC143C,
    Coral = 0xFF7F50,
    SkyBlue = 0x87CEEB,
    Navy = 0x000080,
    Silver = 0xC0C0C0,
    Gray = 0x808080
  };

  CRGB() : r(0), g(0), b(0) {}
  CRGB(uint8_t ir, uint8_t ig, uint8_t ib) : r(ir), g(ig), b(ib) {}
  CRGB(uint32_t colorcode)
      : r((uint8_t)((colorcode >> 16) & 0xFF)),
        g((uint8_t)((colorcode >> 8) & 0xFF)),
        b((uint8_t)(colorcode & 0xFF)) {}
  CRGB(HTMLColorCode code) : CRGB((uint32_t)code) {}
  CRGB(const CHSV &hsv);

  CRGB &operator=(uint32_t colorcode) {
    r = (uint8_t)((colorcode >> 16) & 0xFF);
    g = (uint8_t)((colorcode >> 8) & 0xFF);
    b = (uint8_t)(colorcode & 0xFF);
    return *this;
  }

  CRGB &operator=(HTMLColorCode code) { return (*this = (uint32_t)code); }
  CRGB &operator=(const CHSV &hsv);

  CRGB &setRGB(uint8_t nr, uint8_t ng, uint8_t nb) {
    r = nr;
    g = ng;
    b = nb;
    return *this;
  }

  CRGB &setHSV(uint8_t hue, uint8_t sat, uint8_t val);

  CRGB &setColorCode(uint32_t colorcode) { return (*this = colorcode); }

  CRGB &nscale8(uint8_t scaledown) {
    r = scale8(r, scaledown);
    g = scale8(g, scaledown);
    b = scale8(b, scaledown);
    return *this;
  }

  CRGB &fadeToBlackBy(uint8_t fadefactor) {
    return nscale8((uint8_t)(255U - fadefactor));
  }

  CRGB &operator+=(const CRGB &rhs) {
    r = qadd8(r, rhs.r);
    g = qadd8(g, rhs.g);
    b = qadd8(b, rhs.b);
    return *this;
  }

  CRGB &operator-=(const CRGB &rhs) {
    r = qsub8(r, rhs.r);
    g = qsub8(g, rhs.g);
    b = qsub8(b, rhs.b);
    return *this;
  }

  bool operator==(const CRGB &rhs) const {
    return r == rhs.r && g == rhs.g && b == rhs.b;
  }

  bool operator!=(const CRGB &rhs) const { return !(*this == rhs); }
  explicit operator bool() const { return (r | g | b) != 0; }
};

inline void hsv2rgb_spectrum(const CHSV &hsv, CRGB &rgb) {
  uint8_t h = hsv.h;
  uint8_t s = hsv.s;
  uint8_t v = hsv.v;
  if (s == 0) {
    rgb.setRGB(v, v, v);
    return;
  }
  uint8_t region = h / 43U;
  uint8_t remainder = (uint8_t)((h - (region * 43U)) * 6U);
  uint8_t p = (uint8_t)(((uint16_t)v * (255U - s)) >> 8);
  uint8_t q = (uint8_t)(((uint16_t)v * (255U - (((uint16_t)s * remainder) >> 8))) >> 8);
  uint8_t t = (uint8_t)(((uint16_t)v * (255U - (((uint16_t)s * (255U - remainder)) >> 8))) >> 8);
  switch (region) {
    case 0: rgb.setRGB(v, t, p); break;
    case 1: rgb.setRGB(q, v, p); break;
    case 2: rgb.setRGB(p, v, t); break;
    case 3: rgb.setRGB(p, q, v); break;
    case 4: rgb.setRGB(t, p, v); break;
    default: rgb.setRGB(v, p, q); break;
  }
}

inline void hsv2rgb_rainbow(const CHSV &hsv, CRGB &rgb) {
  hsv2rgb_spectrum(hsv, rgb);
}

inline CRGB::CRGB(const CHSV &hsv) : r(0), g(0), b(0) {
  hsv2rgb_rainbow(hsv, *this);
}

inline CRGB &CRGB::operator=(const CHSV &hsv) {
  hsv2rgb_rainbow(hsv, *this);
  return *this;
}

inline CRGB &CRGB::setHSV(uint8_t hue, uint8_t sat, uint8_t val) {
  hsv2rgb_rainbow(CHSV(hue, sat, val), *this);
  return *this;
}

inline void fill_solid(CRGB *leds, int numToFill, const CRGB &color) {
  for (int i = 0; i < numToFill; ++i) leds[i] = color;
}

inline void fill_solid(CRGB *leds, int numToFill, const CHSV &color) {
  CRGB rgb(color);
  fill_solid(leds, numToFill, rgb);
}

inline void fill_rainbow(CRGB *leds, int numToFill, uint8_t initialHue, uint8_t deltaHue = 5) {
  CHSV hsv(initialHue, 255, 255);
  for (int i = 0; i < numToFill; ++i) {
    leds[i] = hsv;
    hsv.h = (uint8_t)(hsv.h + deltaHue);
  }
}

inline void fadeToBlackBy(CRGB *leds, uint16_t numLeds, uint8_t fadeBy) {
  for (uint16_t i = 0; i < numLeds; ++i) leds[i].fadeToBlackBy(fadeBy);
}

inline void nscale8(CRGB *leds, uint16_t numLeds, uint8_t scale) {
  for (uint16_t i = 0; i < numLeds; ++i) leds[i].nscale8(scale);
}

uint8_t sin8(uint8_t theta);
inline uint8_t cos8(uint8_t theta) { return sin8((uint8_t)(theta + 64U)); }

inline uint8_t beat8(uint16_t beatsPerMinute, uint32_t timebase = 0) {
  uint32_t elapsed = millis() - timebase;
  return (uint8_t)((elapsed * (uint32_t)beatsPerMinute * 256UL) / 60000UL);
}

inline uint8_t beatsin8(uint16_t beatsPerMinute, uint8_t lowest = 0, uint8_t highest = 255,
                        uint32_t timebase = 0, uint8_t phaseOffset = 0) {
  uint8_t beat = (uint8_t)(beat8(beatsPerMinute, timebase) + phaseOffset);
  uint8_t s = sin8(beat);
  uint8_t range = (uint8_t)(highest - lowest);
  return (uint8_t)(lowest + scale8(s, range));
}

#define RIGLIB_FL_CONCAT2(a, b) a##b
#define RIGLIB_FL_CONCAT(a, b) RIGLIB_FL_CONCAT2(a, b)
#define EVERY_N_MILLISECONDS(N)                                                \
  static uint32_t RIGLIB_FL_CONCAT(_fl_t_, __LINE__) = 0;                      \
  for (bool RIGLIB_FL_CONCAT(_fl_r_, __LINE__) =                               \
           (millis() - RIGLIB_FL_CONCAT(_fl_t_, __LINE__) >= (uint32_t)(N))    \
               ? ((RIGLIB_FL_CONCAT(_fl_t_, __LINE__) = millis()), true)       \
               : false;                                                        \
       RIGLIB_FL_CONCAT(_fl_r_, __LINE__);                                     \
       RIGLIB_FL_CONCAT(_fl_r_, __LINE__) = false)

// Chipset selector tags matching FastLED template signatures.
template <uint8_t DATA_PIN, EOrder RGB_ORDER = GRB> class WS2812 {};
template <uint8_t DATA_PIN, EOrder RGB_ORDER = GRB> class WS2812B {};
template <uint8_t DATA_PIN, EOrder RGB_ORDER = GRB> class WS2811 {};
template <uint8_t DATA_PIN, EOrder RGB_ORDER = GRB> class SK6812 {};
template <uint8_t DATA_PIN> class NEOPIXEL {};

class CLEDController {
public:
  CLEDController() = default;
  void configure(int16_t pin, CRGB *leds, uint16_t count, EOrder order, bool is800KHz);
  void showLeds(uint8_t brightness);
  void clearLedData();
  int size() const { return (int)_count; }
  CRGB *leds() const { return _leds; }

private:
  int16_t _pin = -1;
  CRGB *_leds = nullptr;
  uint16_t _count = 0;
  EOrder _order = GRB;
  bool _is800KHz = true;
  bool _begun = false;
  uint32_t _endTime = 0;
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
  int16_t _rmtPin = -1;
#endif
};

class CFastLED {
public:
  static constexpr uint8_t MAX_CONTROLLERS = 8;

  CFastLED() = default;

  template <template <uint8_t DATA_PIN, EOrder RGB_ORDER> class CHIPSET,
            uint8_t DATA_PIN, EOrder RGB_ORDER = GRB>
  CLEDController &addLeds(CRGB *data, int nLedsOrOffset, int nLedsIfOffset = 0) {
    CRGB *ptr = nLedsIfOffset > 0 ? (data + nLedsOrOffset) : data;
    uint16_t cnt = (uint16_t)(nLedsIfOffset > 0 ? nLedsIfOffset : nLedsOrOffset);
    return registerController((int16_t)DATA_PIN, ptr, cnt, RGB_ORDER, true);
  }

  template <template <uint8_t DATA_PIN> class CHIPSET, uint8_t DATA_PIN>
  CLEDController &addLeds(CRGB *data, int nLedsOrOffset, int nLedsIfOffset = 0) {
    CRGB *ptr = nLedsIfOffset > 0 ? (data + nLedsOrOffset) : data;
    uint16_t cnt = (uint16_t)(nLedsIfOffset > 0 ? nLedsIfOffset : nLedsOrOffset);
    return registerController((int16_t)DATA_PIN, ptr, cnt, GRB, true);
  }

  void setBrightness(uint8_t scale) { _brightness = scale; }
  uint8_t getBrightness() const { return _brightness; }

  void show() { show(_brightness); }

  void show(uint8_t scale) {
    for (uint8_t i = 0; i < _controllerCount; ++i) {
      _controllers[i].showLeds(scale);
    }
  }

  void clear(bool writeData = false) {
    for (uint8_t i = 0; i < _controllerCount; ++i) {
      _controllers[i].clearLedData();
    }
    if (writeData) show();
  }

  void clearData() { clear(false); }

  void delay(unsigned long ms) {
    unsigned long start = millis();
    do {
      show();
      ::delay(1);
    } while ((millis() - start) < ms);
  }

  int count() const { return _controllerCount; }
  CLEDController &operator[](int idx) { return _controllers[idx]; }

private:
  CLEDController &registerController(int16_t pin, CRGB *data, uint16_t count, EOrder order, bool is800KHz) {
    uint8_t slot = _controllerCount < MAX_CONTROLLERS ? _controllerCount++ : (uint8_t)(MAX_CONTROLLERS - 1);
    _controllers[slot].configure(pin, data, count, order, is800KHz);
    return _controllers[slot];
  }

  CLEDController _controllers[MAX_CONTROLLERS];
  uint8_t _controllerCount = 0;
  uint8_t _brightness = 255;
};

extern CFastLED FastLED;
