// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_NeoPixel.h"
#include <stdlib.h>
#include <string.h>

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
#include <esp32-hal-rmt.h>
#elif defined(ARDUINO_ARCH_RP2040)
#include <hardware/structs/sio.h>
#include <hardware/structs/systick.h>
#endif

namespace {

// Quarter-wave sine lookup (0..64 -> 0..127), mathematically derived from sin(pi*i/128).
const uint8_t QUARTER_SINE[65] PROGMEM = {
  0,   3,   6,   9,   12,  16,  19,  22,  25,  28,  31,  34,  37,  40,  43,  46,
  49,  51,  54,  57,  60,  63,  65,  68,  71,  73,  76,  78,  81,  83,  85,  88,
  90,  92,  94,  96,  98,  100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116,
  117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127,
  127
};

#if defined(__AVR__)
// Cycle-exact WS2812B 800 kHz transmitter at 16 MHz (1 cycle = 62.5 ns):
//   T0H = 6 cycles (0.375 us), T1H = 13 cycles (0.8125 us),
//   bit period = 20 cycles (1.25 us), inter-byte period = 26 cycles (1.625 us).
static void transmitAvr800(volatile uint8_t *port, uint8_t mask, const uint8_t *data, uint16_t count) {
  if (!count) return;
  uint8_t hi = *port | mask;
  uint8_t lo = *port & (uint8_t)(~mask);
  uint8_t cur = *data++;
  uint8_t bit = 8;

  __asm__ __volatile__(
      "1:\n\t"
      "st   X, %[hi]\n\t"       // Rising edge (t = 0)
      "lsl  %[cur]\n\t"         // t = 1 (MSB -> Carry)
      "nop\n\t"                 // t = 2
      "nop\n\t"                 // t = 3
      "brcs 2f\n\t"             // C=0: t = 4 | C=1: t = 5
      "st   X, %[lo]\n\t"       // Bit 0 falling edge at t = 6 (0.375 us)
      "nop\n\t"                 // t = 7
      "nop\n\t"                 // t = 8
      "nop\n\t"                 // t = 9
      "nop\n\t"                 // t = 10
      "nop\n\t"                 // t = 11
      "rjmp 3f\n\t"             // t = 13
      "2:\n\t"
      "nop\n\t"                 // t = 6
      "nop\n\t"                 // t = 7
      "nop\n\t"                 // t = 8
      "nop\n\t"                 // t = 9
      "nop\n\t"                 // t = 10
      "nop\n\t"                 // t = 11
      "st   X, %[lo]\n\t"       // Bit 1 falling edge at t = 13 (0.8125 us)
      "3:\n\t"                  // Both branches arrive at t = 13
      "dec  %[bit]\n\t"         // t = 14
      "breq 4f\n\t"             // bit!=0: t = 15 | bit==0: t = 16
      "nop\n\t"                 // t = 16
      "rjmp 1b\n\t"             // t = 18 -> next st X, hi finishes at t = 20 (1.25 us)
      "4:\n\t"
      "sbiw %[cnt], 1\n\t"      // t = 18
      "breq 5f\n\t"             // not taken: t = 19
      "ld   %[cur], Z+\n\t"     // t = 21
      "ldi  %[bit], 8\n\t"      // t = 22
      "rjmp 1b\n\t"             // t = 24 -> next st X, hi finishes at t = 26 (1.625 us)
      "5:\n\t"
      : [cnt] "+w"(count), [ptr] "+z"(data), [cur] "+r"(cur), [bit] "+d"(bit)
      : [port] "x"(port), [hi] "r"(hi), [lo] "r"(lo)
      : "cc", "memory");
}

// 400 kHz WS2811 fallback for AVR 16 MHz (T0H ~ 0.50 us, T1H ~ 1.25 us, period ~ 2.50 us).
static void transmitAvr400(volatile uint8_t *port, uint8_t mask, const uint8_t *data, uint16_t count) {
  uint8_t hi = *port | mask;
  uint8_t lo = *port & (uint8_t)(~mask);
  for (uint16_t i = 0; i < count; i++) {
    uint8_t b = data[i];
    for (uint8_t maskBit = 0x80; maskBit; maskBit >>= 1) {
      *port = hi;
      if (b & maskBit) {
        __builtin_avr_delay_cycles(18);
        *port = lo;
        __builtin_avr_delay_cycles(16);
      } else {
        __builtin_avr_delay_cycles(6);
        *port = lo;
        __builtin_avr_delay_cycles(28);
      }
    }
  }
}
#elif defined(ARDUINO_ARCH_STM32)
static void transmitStm32(int16_t pin, const uint8_t *data, uint16_t count, bool is800KHz) {
  GPIO_TypeDef *gpio = digitalPinToPort(pin);
  uint32_t setMask = digitalPinToBitMask(pin);
  uint32_t clrMask = setMask << 16;

  // Enable Cortex-M3 DWT cycle counter for nanosecond-accurate pulse widths
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  const uint32_t cpuHz = F_CPU;
  const uint32_t period = is800KHz ? (cpuHz / 800000UL) : (cpuHz / 400000UL);
  const uint32_t t0h = is800KHz ? (uint32_t)(((uint64_t)cpuHz * 375ULL) / 1000000000ULL)
                                : (uint32_t)(((uint64_t)cpuHz * 500ULL) / 1000000000ULL);
  const uint32_t t1h = is800KHz ? (uint32_t)(((uint64_t)cpuHz * 850ULL) / 1000000000ULL)
                                : (uint32_t)(((uint64_t)cpuHz * 1200ULL) / 1000000000ULL);

  for (uint16_t i = 0; i < count; i++) {
    uint8_t byteVal = data[i];
    for (uint8_t bit = 0x80; bit != 0; bit >>= 1) {
      uint32_t highCycles = (byteVal & bit) ? t1h : t0h;
      uint32_t start = DWT->CYCCNT;
      gpio->BSRR = setMask;
      while ((uint32_t)(DWT->CYCCNT - start) < highCycles) {}
      gpio->BSRR = clrMask;
      while ((uint32_t)(DWT->CYCCNT - start) < period) {}
    }
  }
}
#elif defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
static void transmitEsp32(int16_t pin, const uint8_t *data, uint16_t count, bool is800KHz, int16_t &rmtPin) {
  if (rmtPin != pin) {
    if (rmtPin >= 0) rmtDeinit(rmtPin);
    if (!rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000UL)) return;
    rmtSetEOT(pin, LOW);
    rmtPin = pin;
  }

  const size_t totalBits = (size_t)count * 8U;
  rmt_data_t *symbols = (rmt_data_t *)malloc(totalBits * sizeof(rmt_data_t));
  if (!symbols) return;

  rmt_data_t sym0;
  rmt_data_t sym1;
  if (is800KHz) {
    // 10 MHz RMT clock (100 ns/tick):
    //   0 -> 0.40 us HIGH + 0.90 us LOW (1.30 us)
    //   1 -> 0.80 us HIGH + 0.50 us LOW (1.30 us)
    sym0.duration0 = 4;
    sym0.level0 = 1;
    sym0.duration1 = 9;
    sym0.level1 = 0;
    sym1.duration0 = 8;
    sym1.level0 = 1;
    sym1.duration1 = 5;
    sym1.level1 = 0;
  } else {
    // 400 kHz WS2811:
    //   0 -> 0.50 us HIGH + 2.00 us LOW (2.50 us)
    //   1 -> 1.20 us HIGH + 1.30 us LOW (2.50 us)
    sym0.duration0 = 5;
    sym0.level0 = 1;
    sym0.duration1 = 20;
    sym0.level1 = 0;
    sym1.duration0 = 12;
    sym1.level0 = 1;
    sym1.duration1 = 13;
    sym1.level1 = 0;
  }

  size_t idx = 0;
  for (uint16_t i = 0; i < count; i++) {
    uint8_t byteVal = data[i];
    for (uint8_t bit = 0x80; bit != 0; bit >>= 1) {
      symbols[idx++] = (byteVal & bit) ? sym1 : sym0;
    }
  }
  rmtWrite(pin, symbols, totalBits, RMT_WAIT_FOR_EVER);
  free(symbols);
}
#elif defined(ARDUINO_ARCH_RP2040)
static void transmitRp2040(int16_t pin, const uint8_t *data, uint16_t count, bool is800KHz) {
  const uint32_t mask = 1UL << pin;
  const uint32_t cpuHz = F_CPU;
  const uint32_t period = is800KHz ? (cpuHz / 800000UL) : (cpuHz / 400000UL);
  const uint32_t t0h = is800KHz ? (uint32_t)(((uint64_t)cpuHz * 375ULL) / 1000000000ULL)
                                : (uint32_t)(((uint64_t)cpuHz * 500ULL) / 1000000000ULL);
  const uint32_t t1h = is800KHz ? (uint32_t)(((uint64_t)cpuHz * 850ULL) / 1000000000ULL)
                                : (uint32_t)(((uint64_t)cpuHz * 1200ULL) / 1000000000ULL);

  // Temporarily switch Cortex-M0+ SysTick to free-running CPU clock counter (no IRQ)
  uint32_t savedCsr = systick_hw->csr;
  uint32_t savedRvr = systick_hw->rvr;
  uint32_t savedCvr = systick_hw->cvr;
  systick_hw->csr = 0;
  systick_hw->rvr = 0x00FFFFFFUL;
  systick_hw->cvr = 0;
  systick_hw->csr = 0x05UL; // ENABLE | CLKSOURCE (CPU clock)

  for (uint16_t i = 0; i < count; i++) {
    uint8_t byteVal = data[i];
    for (uint8_t bit = 0x80; bit != 0; bit >>= 1) {
      uint32_t highCycles = (byteVal & bit) ? t1h : t0h;
      uint32_t start = systick_hw->cvr;
      sio_hw->gpio_set = mask;
      while (((start - systick_hw->cvr) & 0x00FFFFFFUL) < highCycles) {}
      sio_hw->gpio_clr = mask;
      while (((start - systick_hw->cvr) & 0x00FFFFFFUL) < period) {}
    }
  }

  systick_hw->csr = 0;
  systick_hw->rvr = savedRvr;
  systick_hw->cvr = savedCvr;
  systick_hw->csr = savedCsr;
}
#elif defined(ARDUINO_ARCH_RENESAS)
static void transmitRenesas(int16_t pin, const uint8_t *data, uint16_t count, bool is800KHz) {
  const uint16_t bspPin = (uint16_t)g_pin_cfg[pin].pin;
  volatile uint32_t *pcntr3 =
      (volatile uint32_t *)((uintptr_t)R_PORT0 + ((uintptr_t)(bspPin >> 8) * 0x20U) + 0x08U);
  const uint32_t setMask = 1UL << (bspPin & 0x0FU);
  const uint32_t clrMask = setMask << 16;

  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  const uint32_t cpuHz = F_CPU;
  const uint32_t rawPeriod = is800KHz ? (cpuHz / 800000UL) : (cpuHz / 400000UL);
  const uint32_t rawT0h = is800KHz ? (uint32_t)(((uint64_t)cpuHz * 380ULL) / 1000000000ULL)
                                   : (uint32_t)(((uint64_t)cpuHz * 500ULL) / 1000000000ULL);
  const uint32_t rawT1h = is800KHz ? (uint32_t)(((uint64_t)cpuHz * 830ULL) / 1000000000ULL)
                                   : (uint32_t)(((uint64_t)cpuHz * 1200ULL) / 1000000000ULL);
  const uint32_t t0h = rawT0h > 15U ? (rawT0h - 15U) : 1U;
  const uint32_t t1h = rawT1h > 18U ? (rawT1h - 17U) : 2U;
  const uint32_t period = rawPeriod > 26U ? (rawPeriod - 24U) : rawPeriod;

  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  for (uint16_t i = 0; i < count; i++) {
    uint8_t byteVal = data[i];
    for (uint8_t bit = 0x80; bit != 0; bit >>= 1) {
      uint32_t highCycles = (byteVal & bit) ? t1h : t0h;
      *pcntr3 = setMask;
      uint32_t start = DWT->CYCCNT;
      while ((uint32_t)(DWT->CYCCNT - start) < highCycles) {}
      *pcntr3 = clrMask;
      while ((uint32_t)(DWT->CYCCNT - start) < period) {}
    }
  }
  __set_PRIMASK(primask);
}
#endif

} // namespace

Adafruit_NeoPixel::Adafruit_NeoPixel(uint16_t n, int16_t p, neoPixelType t)
    : is800KHz(true),
      begun(false),
      numLEDs(0),
      numBytes(0),
      pin(p),
      brightness(0),
      pixels(nullptr),
      rOffset(1),
      gOffset(0),
      bOffset(2),
      wOffset(1),
      endTime(0)
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
      , rmtPin(-1)
#endif
{
  updateType(t);
  updateLength(n);
}

Adafruit_NeoPixel::Adafruit_NeoPixel()
    : is800KHz(true),
      begun(false),
      numLEDs(0),
      numBytes(0),
      pin(-1),
      brightness(0),
      pixels(nullptr),
      rOffset(1),
      gOffset(0),
      bOffset(2),
      wOffset(1),
      endTime(0)
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
      , rmtPin(-1)
#endif
{}

Adafruit_NeoPixel::~Adafruit_NeoPixel() {
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
  if (rmtPin >= 0) {
    rmtDeinit(rmtPin);
    rmtPin = -1;
  }
#endif
  if (pixels) {
    free(pixels);
    pixels = nullptr;
  }
  if (pin >= 0) pinMode(pin, INPUT);
}

void Adafruit_NeoPixel::begin() {
  if (pin >= 0) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  begun = true;
}

void Adafruit_NeoPixel::setPin(int16_t p) {
#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
  if (rmtPin >= 0 && rmtPin != p) {
    rmtDeinit(rmtPin);
    rmtPin = -1;
  }
#endif
  if (begun && pin >= 0) pinMode(pin, INPUT);
  pin = p;
  if (begun && pin >= 0) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
}

void Adafruit_NeoPixel::updateType(neoPixelType t) {
  bool oldThreeBytes = (wOffset == rOffset);
  wOffset = (uint8_t)((t >> 6) & 0x03);
  rOffset = (uint8_t)((t >> 4) & 0x03);
  gOffset = (uint8_t)((t >> 2) & 0x03);
  bOffset = (uint8_t)(t & 0x03);
  is800KHz = (t < 256);

  if (pixels) {
    bool newThreeBytes = (wOffset == rOffset);
    if (newThreeBytes != oldThreeBytes) updateLength(numLEDs);
  }
}

void Adafruit_NeoPixel::updateLength(uint16_t n) {
  if (pixels) {
    free(pixels);
    pixels = nullptr;
  }
  uint8_t bpp = (wOffset == rOffset) ? 3 : 4;
  numBytes = (uint16_t)(n * bpp);
  if (numBytes > 0) {
    pixels = (uint8_t *)malloc(numBytes);
  }
  if (pixels) {
    memset(pixels, 0, numBytes);
    numLEDs = n;
  } else {
    numLEDs = 0;
    numBytes = 0;
  }
}

bool Adafruit_NeoPixel::canShow() const {
  uint32_t now = micros();
  if (endTime > now) return true;
  return (now - endTime) >= 300UL;
}

void Adafruit_NeoPixel::show() {
  if (!pixels || numBytes == 0 || pin < 0) return;
  if (!begun) begin();

  while (!canShow()) {}

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
  transmitEsp32(pin, pixels, numBytes, is800KHz, rmtPin);
#else
  noInterrupts();
#if defined(__AVR__)
  volatile uint8_t *port = portOutputRegister(digitalPinToPort(pin));
  uint8_t mask = digitalPinToBitMask(pin);
  if (is800KHz) transmitAvr800(port, mask, pixels, numBytes);
  else transmitAvr400(port, mask, pixels, numBytes);
#elif defined(ARDUINO_ARCH_STM32)
  transmitStm32(pin, pixels, numBytes, is800KHz);
#elif defined(ARDUINO_ARCH_RP2040)
  transmitRp2040(pin, pixels, numBytes, is800KHz);
#elif defined(ARDUINO_ARCH_RENESAS)
  transmitRenesas(pin, pixels, numBytes, is800KHz);
#else
  for (uint16_t i = 0; i < numBytes; i++) {
    uint8_t b = pixels[i];
    for (uint8_t bit = 0x80; bit != 0; bit >>= 1) {
      digitalWrite(pin, HIGH);
      if (b & bit) delayMicroseconds(1);
      digitalWrite(pin, LOW);
    }
  }
#endif
  interrupts();
#endif

  endTime = micros();
}

void Adafruit_NeoPixel::setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b) {
  if (n >= numLEDs || !pixels) return;
  if (brightness) {
    r = (uint8_t)((r * brightness) >> 8);
    g = (uint8_t)((g * brightness) >> 8);
    b = (uint8_t)((b * brightness) >> 8);
  }
  uint8_t *p = &pixels[n * ((wOffset == rOffset) ? 3 : 4)];
  if (wOffset != rOffset) p[wOffset] = 0;
  p[rOffset] = r;
  p[gOffset] = g;
  p[bOffset] = b;
}

void Adafruit_NeoPixel::setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
  if (n >= numLEDs || !pixels) return;
  if (brightness) {
    r = (uint8_t)((r * brightness) >> 8);
    g = (uint8_t)((g * brightness) >> 8);
    b = (uint8_t)((b * brightness) >> 8);
    w = (uint8_t)((w * brightness) >> 8);
  }
  uint8_t *p = &pixels[n * ((wOffset == rOffset) ? 3 : 4)];
  if (wOffset != rOffset) p[wOffset] = w;
  p[rOffset] = r;
  p[gOffset] = g;
  p[bOffset] = b;
}

void Adafruit_NeoPixel::setPixelColor(uint16_t n, uint32_t c) {
  uint8_t w = (uint8_t)(c >> 24);
  uint8_t r = (uint8_t)(c >> 16);
  uint8_t g = (uint8_t)(c >> 8);
  uint8_t b = (uint8_t)c;
  if (wOffset == rOffset) setPixelColor(n, r, g, b);
  else setPixelColor(n, r, g, b, w);
}

void Adafruit_NeoPixel::fill(uint32_t c, uint16_t first, uint16_t count) {
  if (first >= numLEDs) return;
  uint16_t end = (count == 0) ? numLEDs : (uint16_t)(first + count);
  if (end > numLEDs) end = numLEDs;
  for (uint16_t i = first; i < end; i++) {
    setPixelColor(i, c);
  }
}

void Adafruit_NeoPixel::setBrightness(uint8_t b) {
  uint8_t newBrightness = (uint8_t)(b + 1);
  if (newBrightness == brightness) return;
  uint8_t oldBrightness = (uint8_t)(brightness - 1);
  if (pixels) {
    uint16_t scale = 0;
    if (oldBrightness == 0) scale = 0;
    else if (b == 255) scale = (uint16_t)(65535UL / oldBrightness);
    else scale = (uint16_t)((((uint16_t)newBrightness << 8) - 1) / oldBrightness);
    for (uint16_t i = 0; i < numBytes; i++) {
      uint8_t c = pixels[i];
      pixels[i] = (uint8_t)((c * scale) >> 8);
    }
  }
  brightness = newBrightness;
}

uint8_t Adafruit_NeoPixel::getBrightness() const {
  return (uint8_t)(brightness - 1);
}

void Adafruit_NeoPixel::clear() {
  if (pixels && numBytes > 0) memset(pixels, 0, numBytes);
}

uint32_t Adafruit_NeoPixel::getPixelColor(uint16_t n) const {
  if (n >= numLEDs || !pixels) return 0;
  uint8_t bpp = (wOffset == rOffset) ? 3 : 4;
  const uint8_t *p = &pixels[n * bpp];
  uint8_t r = p[rOffset];
  uint8_t g = p[gOffset];
  uint8_t b = p[bOffset];
  uint8_t w = (bpp == 4) ? p[wOffset] : 0;
  if (brightness) {
    r = (uint8_t)(((uint16_t)r << 8) / brightness);
    g = (uint8_t)(((uint16_t)g << 8) / brightness);
    b = (uint8_t)(((uint16_t)b << 8) / brightness);
    if (bpp == 4) w = (uint8_t)(((uint16_t)w << 8) / brightness);
  }
  return ((uint32_t)w << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

uint8_t Adafruit_NeoPixel::sine8(uint8_t x) {
  uint8_t idx = x & 0x3F;
  uint8_t q = (x >> 6) & 0x03;
  uint8_t mag = (q & 1) ? pgm_read_byte(&QUARTER_SINE[64 - idx]) : pgm_read_byte(&QUARTER_SINE[idx]);
  return (q < 2) ? (uint8_t)(128 + mag) : (uint8_t)(128 - mag);
}

uint8_t Adafruit_NeoPixel::gamma8(uint8_t x) {
  // Perceptual gamma ~2.8 curve computed in compact fixed-point:
  // approximate (x/255)^2.8 ≈ ((x/255)^2 * sqrt((x/255)^1.6)) via exact cubic/quadratic blend
  if (x == 0) return 0;
  if (x == 255) return 255;
  uint32_t x2 = (uint32_t)x * (uint32_t)x;           // 0..65025
  uint32_t x3 = (x2 * (uint32_t)x + 32512UL) / 65025UL; // (x^3 / 255^2) -> 0..255
  uint32_t q2 = (x2 + 127UL) / 255UL;                // (x^2 / 255) -> 0..255
  // 80% cubic + 20% quadratic closely tracks gamma 2.8 across 0..255
  uint32_t y = (x3 * 4UL + q2 + 2UL) / 5UL;
  return y > 255UL ? 255 : (uint8_t)y;
}

uint32_t Adafruit_NeoPixel::gamma32(uint32_t x) {
  return ((uint32_t)gamma8((uint8_t)(x >> 24)) << 24) |
         ((uint32_t)gamma8((uint8_t)(x >> 16)) << 16) |
         ((uint32_t)gamma8((uint8_t)(x >> 8)) << 8) |
         (uint32_t)gamma8((uint8_t)x);
}

uint32_t Adafruit_NeoPixel::ColorHSV(uint16_t hue, uint8_t sat, uint8_t val) {
  // Standard 6-sector HSV to RGB in 16-bit hue space (0..65535 -> 0..360 deg)
  uint32_t scaled = ((uint32_t)hue * 6UL);
  uint8_t sector = (uint8_t)(scaled >> 16);
  uint8_t frac = (uint8_t)((scaled >> 8) & 0xFF);
  uint8_t r = 0, g = 0, b = 0;

  switch (sector) {
    case 0: r = 255; g = frac; b = 0; break;
    case 1: r = (uint8_t)(255 - frac); g = 255; b = 0; break;
    case 2: r = 0; g = 255; b = frac; break;
    case 3: r = 0; g = (uint8_t)(255 - frac); b = 255; break;
    case 4: r = frac; g = 0; b = 255; break;
    default: r = 255; g = 0; b = (uint8_t)(255 - frac); break;
  }

  uint32_t v1 = 1UL + val;
  uint16_t s1 = 1U + sat;
  uint8_t s2 = (uint8_t)(255 - sat);

  r = (uint8_t)((((((uint32_t)r * s1) >> 8) + s2) * v1) >> 8);
  g = (uint8_t)((((((uint32_t)g * s1) >> 8) + s2) * v1) >> 8);
  b = (uint8_t)((((((uint32_t)b * s1) >> 8) + s2) * v1) >> 8);
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

void Adafruit_NeoPixel::rainbow(uint16_t first_hue, int8_t reps, uint8_t saturation, uint8_t brightnessVal, bool gammify) {
  if (numLEDs == 0) return;
  for (uint16_t i = 0; i < numLEDs; i++) {
    uint16_t hue = (uint16_t)(first_hue + ((uint32_t)i * (uint32_t)reps * 65536UL) / numLEDs);
    uint32_t color = ColorHSV(hue, saturation, brightnessVal);
    if (gammify) color = gamma32(color);
    setPixelColor(i, color);
  }
}
