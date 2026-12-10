// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Encoder.h"

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
#define RIGLIB_ENC_ISR IRAM_ATTR
#else
#define RIGLIB_ENC_ISR
#endif

namespace {

constexpr uint8_t MAX_IRQ_SLOTS = 8;

// Gray-code quadrature state transition table indexed by (newState << 2) | oldState
// where bit0 = pin1 and bit1 = pin2.
const int8_t QUAD_DELTA[16] = {
    0,  1, -1,  2,
   -1,  0, -2,  1,
    1, -2,  0, -1,
    2, -1,  1,  0
};

Encoder_internal_state_t *g_slots[MAX_IRQ_SLOTS] = {nullptr};

static void RIGLIB_ENC_ISR dispatchSlot(uint8_t idx) {
  Encoder_internal_state_t *s = g_slots[idx];
  if (s) Encoder::update(s);
}

static void RIGLIB_ENC_ISR isr0() { dispatchSlot(0); }
static void RIGLIB_ENC_ISR isr1() { dispatchSlot(1); }
static void RIGLIB_ENC_ISR isr2() { dispatchSlot(2); }
static void RIGLIB_ENC_ISR isr3() { dispatchSlot(3); }
static void RIGLIB_ENC_ISR isr4() { dispatchSlot(4); }
static void RIGLIB_ENC_ISR isr5() { dispatchSlot(5); }
static void RIGLIB_ENC_ISR isr6() { dispatchSlot(6); }
static void RIGLIB_ENC_ISR isr7() { dispatchSlot(7); }

typedef void (*IsrFn)();
const IsrFn ISR_TABLE[MAX_IRQ_SLOTS] = {isr0, isr1, isr2, isr3, isr4, isr5, isr6, isr7};

static int8_t attachSlot(uint8_t pin, Encoder_internal_state_t *state) {
#if defined(ENCODER_DO_NOT_USE_INTERRUPTS)
  (void)pin;
  (void)state;
  return -1;
#else
  int irq = digitalPinToInterrupt(pin);
  if (irq == NOT_AN_INTERRUPT) return -1;
  for (uint8_t i = 0; i < MAX_IRQ_SLOTS; i++) {
    if (g_slots[i] == nullptr) {
      g_slots[i] = state;
      attachInterrupt(irq, ISR_TABLE[i], CHANGE);
      return (int8_t)i;
    }
  }
  return -1;
#endif
}

static void detachSlot(uint8_t pin, int8_t &slot) {
  if (slot < 0) return;
#if !defined(ENCODER_DO_NOT_USE_INTERRUPTS)
  int irq = digitalPinToInterrupt(pin);
  if (irq != NOT_AN_INTERRUPT) detachInterrupt(irq);
#else
  (void)pin;
#endif
  if ((uint8_t)slot < MAX_IRQ_SLOTS) g_slots[slot] = nullptr;
  slot = -1;
}

} // namespace

Encoder::Encoder(uint8_t pin1, uint8_t pin2)
    : _state{nullptr, nullptr, 0, 0, pin1, pin2, 0, 0},
      _slot1(-1),
      _slot2(-1),
      _interruptsInUse(0),
      _initialized(false) {}

Encoder::~Encoder() {
  detachSlot(_state.pin1, _slot1);
  detachSlot(_state.pin2, _slot2);
}

void Encoder::ensureInitialized() {
  if (_initialized) return;
  _initialized = true;

  pinMode(_state.pin1, INPUT_PULLUP);
  pinMode(_state.pin2, INPUT_PULLUP);

  _state.pin1_register = PIN_TO_BASEREG(_state.pin1);
  _state.pin1_bitmask = PIN_TO_BITMASK(_state.pin1);
  _state.pin2_register = PIN_TO_BASEREG(_state.pin2);
  _state.pin2_bitmask = PIN_TO_BITMASK(_state.pin2);

  uint8_t s = 0;
  if (DIRECT_PIN_READ(_state.pin1_register, _state.pin1_bitmask)) s |= 1U;
  if (DIRECT_PIN_READ(_state.pin2_register, _state.pin2_bitmask)) s |= 2U;
  _state.state = s;

  _slot1 = attachSlot(_state.pin1, &_state);
  _slot2 = attachSlot(_state.pin2, &_state);
  _interruptsInUse = (uint8_t)((_slot1 >= 0 ? 1 : 0) + (_slot2 >= 0 ? 1 : 0));
}

void RIGLIB_ENC_ISR Encoder::update(Encoder_internal_state_t *arg) {
  uint8_t s = arg->state & 0x03U;
  if (DIRECT_PIN_READ(arg->pin1_register, arg->pin1_bitmask)) s |= 4U;
  if (DIRECT_PIN_READ(arg->pin2_register, arg->pin2_bitmask)) s |= 8U;
  arg->state = (uint8_t)(s >> 2);
  arg->position += QUAD_DELTA[s];
}

int32_t Encoder::read() {
  ensureInitialized();
  noInterrupts();
  if (_interruptsInUse < 2) update(&_state);
  int32_t ret = _state.position;
  interrupts();
  return ret;
}

int32_t Encoder::readAndReset() {
  ensureInitialized();
  noInterrupts();
  if (_interruptsInUse < 2) update(&_state);
  int32_t ret = _state.position;
  _state.position = 0;
  interrupts();
  return ret;
}

void Encoder::write(int32_t p) {
  ensureInitialized();
  noInterrupts();
  _state.position = p;
  interrupts();
}
