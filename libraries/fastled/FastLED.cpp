// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "FastLED.h"

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
#include <esp32-hal-rmt.h>
#elif defined(ARDUINO_ARCH_RP2040)
#include <hardware/structs/sio.h>
#include <hardware/structs/systick.h>
#endif

CFastLED FastLED;

namespace {

const uint8_t QUARTER_SINE[65] PROGMEM = {
  0,   3,   6,   9,   12,  16,  19,  22,  25,  28,  31,  34,  37,  40,  43,  46,
  49,  51,  54,  57,  60,  63,  65,  68,  71,  73,  76,  78,  81,  83,  85,  88,
  90,  92,  94,  96,  98,  100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116,
  117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127,
  127
};

#if defined(__AVR__)
static void transmitAvr800(volatile uint8_t *port, uint8_t mask, const uint8_t *data, uint16_t count) {
  if (!count) return;
  uint8_t hi = *port | mask;
  uint8_t lo = *port & (uint8_t)(~mask);
  uint8_t cur = *data++;
  uint8_t bit = 8;

  __asm__ __volatile__(
      "1:\n\t"
      "st   X, %[hi]\n\t"
      "lsl  %[cur]\n\t"
      "nop\n\t"
      "nop\n\t"
      "brcs 2f\n\t"
      "st   X, %[lo]\n\t"
      "nop\n\t"
      "nop\n\t"
      "nop\n\t"
      "nop\n\t"
      "nop\n\t"
      "rjmp 3f\n\t"
      "2:\n\t"
      "nop\n\t"
      "nop\n\t"
      "nop\n\t"
      "nop\n\t"
      "nop\n\t"
      "nop\n\t"
      "st   X, %[lo]\n\t"
      "3:\n\t"
      "dec  %[bit]\n\t"
      "breq 4f\n\t"
      "nop\n\t"
      "rjmp 1b\n\t"
      "4:\n\t"
      "sbiw %[cnt], 1\n\t"
      "breq 5f\n\t"
      "ld   %[cur], Z+\n\t"
      "ldi  %[bit], 8\n\t"
      "rjmp 1b\n\t"
      "5:\n\t"
      : [cnt] "+w"(count), [ptr] "+z"(data), [cur] "+r"(cur), [bit] "+d"(bit)
      : [port] "x"(port), [hi] "r"(hi), [lo] "r"(lo)
      : "cc", "memory");
}
#elif defined(ARDUINO_ARCH_STM32)
static void transmitStm32(int16_t pin, const uint8_t *data, uint16_t count) {
  GPIO_TypeDef *gpio = digitalPinToPort(pin);
  uint32_t setMask = digitalPinToBitMask(pin);
  uint32_t clrMask = setMask << 16;

  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  const uint32_t cpuHz = F_CPU;
  const uint32_t period = cpuHz / 800000UL;
  const uint32_t t0h = (uint32_t)(((uint64_t)cpuHz * 375ULL) / 1000000000ULL);
  const uint32_t t1h = (uint32_t)(((uint64_t)cpuHz * 850ULL) / 1000000000ULL);

  for (uint16_t i = 0; i < count; ++i) {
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
static void transmitEsp32(int16_t pin, const uint8_t *data, uint16_t count, int16_t &rmtPin) {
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
  sym0.duration0 = 4; sym0.level0 = 1; sym0.duration1 = 9; sym0.level1 = 0;
  rmt_data_t sym1;
  sym1.duration0 = 8; sym1.level0 = 1; sym1.duration1 = 5; sym1.level1 = 0;
  size_t idx = 0;
  for (uint16_t i = 0; i < count; ++i) {
    uint8_t byteVal = data[i];
    for (uint8_t bit = 0x80; bit != 0; bit >>= 1) {
      symbols[idx++] = (byteVal & bit) ? sym1 : sym0;
    }
  }
  rmtWrite(pin, symbols, totalBits, RMT_WAIT_FOR_EVER);
  free(symbols);
}
#elif defined(ARDUINO_ARCH_RP2040)
static void transmitRp2040(int16_t pin, const uint8_t *data, uint16_t count) {
  const uint32_t mask = 1UL << pin;
  const uint32_t cpuHz = F_CPU;
  const uint32_t period = cpuHz / 800000UL;
  const uint32_t t0h = (uint32_t)(((uint64_t)cpuHz * 375ULL) / 1000000000ULL);
  const uint32_t t1h = (uint32_t)(((uint64_t)cpuHz * 850ULL) / 1000000000ULL);

  uint32_t savedCsr = systick_hw->csr;
  uint32_t savedRvr = systick_hw->rvr;
  uint32_t savedCvr = systick_hw->cvr;
  systick_hw->csr = 0;
  systick_hw->rvr = 0x00FFFFFFUL;
  systick_hw->cvr = 0;
  systick_hw->csr = 0x05UL;

  for (uint16_t i = 0; i < count; ++i) {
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
  for (uint16_t i = 0; i < count; ++i) {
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

uint8_t sin8(uint8_t theta) {
  uint8_t idx = theta & 0x3F;
  if (theta & 0x40) idx = (uint8_t)(64U - idx);
  uint8_t v = pgm_read_byte(&QUARTER_SINE[idx]);
  return (theta & 0x80) ? (uint8_t)(128U - v) : (uint8_t)(128U + v);
}

void CLEDController::configure(int16_t pin, CRGB *leds, uint16_t count, EOrder order, bool is800KHz) {
  _pin = pin;
  _leds = leds;
  _count = count;
  _order = order;
  _is800KHz = is800KHz;
  _begun = false;
}

void CLEDController::clearLedData() {
  if (_leds && _count > 0) {
    memset(_leds, 0, (size_t)_count * sizeof(CRGB));
  }
}

void CLEDController::showLeds(uint8_t brightness) {
  if (!_leds || _count == 0 || _pin < 0) return;
  if (!_begun) {
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, LOW);
    _begun = true;
  }

  // Enforce >= 300 us WS2812B latch/reset gap between consecutive frames
  while ((uint32_t)(micros() - _endTime) < 300UL) {}

  const uint16_t totalBytes = (uint16_t)(_count * 3U);
  uint8_t stackBuf[192];
  uint8_t *buf = totalBytes <= sizeof(stackBuf) ? stackBuf : (uint8_t *)malloc(totalBytes);
  if (!buf) return;

  const uint8_t c0 = (uint8_t)((_order >> 6) & 0x03);
  const uint8_t c1 = (uint8_t)((_order >> 3) & 0x03);
  const uint8_t c2 = (uint8_t)(_order & 0x03);
  const uint16_t scale = (uint16_t)brightness + 1U;

  for (uint16_t i = 0; i < _count; ++i) {
    const uint8_t *raw = _leds[i].raw;
    uint16_t base = (uint16_t)(i * 3U);
    buf[base + 0] = (brightness == 255) ? raw[c0] : (uint8_t)(((uint16_t)raw[c0] * scale) >> 8);
    buf[base + 1] = (brightness == 255) ? raw[c1] : (uint8_t)(((uint16_t)raw[c1] * scale) >> 8);
    buf[base + 2] = (brightness == 255) ? raw[c2] : (uint8_t)(((uint16_t)raw[c2] * scale) >> 8);
  }

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
  transmitEsp32(_pin, buf, totalBytes, _rmtPin);
#else
  noInterrupts();
#if defined(__AVR__)
  volatile uint8_t *port = portOutputRegister(digitalPinToPort(_pin));
  uint8_t mask = digitalPinToBitMask(_pin);
  transmitAvr800(port, mask, buf, totalBytes);
#elif defined(ARDUINO_ARCH_STM32)
  transmitStm32(_pin, buf, totalBytes);
#elif defined(ARDUINO_ARCH_RP2040)
  transmitRp2040(_pin, buf, totalBytes);
#elif defined(ARDUINO_ARCH_RENESAS)
  transmitRenesas(_pin, buf, totalBytes, _is800KHz);
#endif
  interrupts();
#endif

  _endTime = micros();
  if (buf != stackBuf) {
    free(buf);
  }
}
