// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#if defined(__AVR__)

#include "Servo.h"
#include <avr/interrupt.h>
#include <avr/io.h>

namespace {

constexpr uint16_t PRESCALER = 8U;
constexpr uint16_t TICKS_PER_US = (uint16_t)(F_CPU / (1000000UL * PRESCALER));
constexpr uint16_t REFRESH_TICKS = (uint16_t)((uint32_t)REFRESH_INTERVAL * TICKS_PER_US);

struct ServoSlot {
  volatile uint8_t *portReg;
  uint8_t bitMask;
  uint8_t pin;
  volatile uint16_t ticks;
  volatile bool active;
};

ServoSlot g_slots[MAX_SERVOS];
uint8_t g_servoCount = 0;
volatile int8_t g_channel = -1;
bool g_timerEnabled = false;

static inline uint16_t usToTicks(int us) {
  return (uint16_t)((uint32_t)us * TICKS_PER_US);
}

static inline int ticksToUs(uint16_t ticks) {
  return (int)(ticks / TICKS_PER_US);
}

static bool anyActive() {
  for (uint8_t i = 0; i < g_servoCount; i++) {
    if (g_slots[i].active) return true;
  }
  return false;
}

#if defined(__AVR_ATmega2560__)
#define SERVO_TCCRA TCCR5A
#define SERVO_TCCRB TCCR5B
#define SERVO_CS1 _BV(CS51)
#define SERVO_TCNT TCNT5
#define SERVO_OCRA OCR5A
#define SERVO_TIFR TIFR5
#define SERVO_OCFA _BV(OCF5A)
#define SERVO_TIMSK TIMSK5
#define SERVO_OCIEA _BV(OCIE5A)
#define SERVO_COMPA_VECT TIMER5_COMPA_vect
#else
#define SERVO_TCCRA TCCR1A
#define SERVO_TCCRB TCCR1B
#define SERVO_CS1 _BV(CS11)
#define SERVO_TCNT TCNT1
#define SERVO_OCRA OCR1A
#define SERVO_TIFR TIFR1
#define SERVO_OCFA _BV(OCF1A)
#define SERVO_TIMSK TIMSK1
#define SERVO_OCIEA _BV(OCIE1A)
#define SERVO_COMPA_VECT TIMER1_COMPA_vect
#endif

static void startTimer1() {
  if (g_timerEnabled) return;
  uint8_t oldSREG = SREG;
  cli();
  SERVO_TCCRA = 0;
  SERVO_TCCRB = SERVO_CS1; // Prescaler /8 (0.5 us per tick at 16 MHz)
  SERVO_TCNT = 0;
  SERVO_OCRA = 32;
  SERVO_TIFR = SERVO_OCFA;
  SERVO_TIMSK |= SERVO_OCIEA;
  g_channel = -1;
  g_timerEnabled = true;
  SREG = oldSREG;
}

static void stopTimer1() {
  if (!g_timerEnabled) return;
  uint8_t oldSREG = SREG;
  cli();
  SERVO_TIMSK &= (uint8_t)(~SERVO_OCIEA);
  g_timerEnabled = false;
  g_channel = -1;
  SREG = oldSREG;
}

} // namespace

ISR(SERVO_COMPA_VECT) {
  uint16_t base = SERVO_OCRA;
  if (g_channel < 0) {
    SERVO_TCNT = 0;
    base = 0;
  } else if ((uint8_t)g_channel < g_servoCount && g_slots[g_channel].active) {
    // End pulse for the active channel cleanly at exact compare time
    *(g_slots[g_channel].portReg) &= (uint8_t)(~g_slots[g_channel].bitMask);
  }

  g_channel++;
  while ((uint8_t)g_channel < g_servoCount && !g_slots[g_channel].active) {
    g_channel++;
  }

  if ((uint8_t)g_channel < g_servoCount) {
    ServoSlot &slot = g_slots[g_channel];
    *(slot.portReg) |= slot.bitMask;
    uint16_t nextOcr = (uint16_t)(base + slot.ticks);
    uint16_t now = SERVO_TCNT;
    if ((int16_t)(nextOcr - now) < 16) {
      nextOcr = (uint16_t)(now + 16);
    }
    SERVO_OCRA = nextOcr;
  } else {
    // Finish remaining frame time up to 20 ms refresh interval
    uint16_t now = SERVO_TCNT;
    if ((uint16_t)(now + 16) < REFRESH_TICKS) {
      SERVO_OCRA = REFRESH_TICKS;
    } else {
      SERVO_OCRA = (uint16_t)(now + 16);
    }
    g_channel = -1;
  }
}

Servo::Servo() : _servoIndex(INVALID_SERVO), _minUs(MIN_PULSE_WIDTH), _maxUs(MAX_PULSE_WIDTH) {
  if (g_servoCount < MAX_SERVOS) {
    _servoIndex = g_servoCount++;
    g_slots[_servoIndex].portReg = nullptr;
    g_slots[_servoIndex].bitMask = 0;
    g_slots[_servoIndex].pin = 0;
    g_slots[_servoIndex].ticks = usToTicks(DEFAULT_PULSE_WIDTH);
    g_slots[_servoIndex].active = false;
  }
}

uint8_t Servo::attach(int pin) {
  return attach(pin, MIN_PULSE_WIDTH, MAX_PULSE_WIDTH);
}

uint8_t Servo::attach(int pin, int min, int max) {
  if (_servoIndex >= MAX_SERVOS) return INVALID_SERVO;
  if (min < 200) min = 200;
  if (max > 3000) max = 3000;
  if (max < min) max = min;

  _minUs = (int16_t)min;
  _maxUs = (int16_t)max;

  pinMode((uint8_t)pin, OUTPUT);
  digitalWrite((uint8_t)pin, LOW);

  int curUs = ticksToUs(g_slots[_servoIndex].ticks);
  if (curUs < _minUs) curUs = _minUs;
  if (curUs > _maxUs) curUs = _maxUs;

  uint8_t oldSREG = SREG;
  cli();
  g_slots[_servoIndex].pin = (uint8_t)pin;
  g_slots[_servoIndex].portReg = portOutputRegister(digitalPinToPort(pin));
  g_slots[_servoIndex].bitMask = digitalPinToBitMask(pin);
  g_slots[_servoIndex].ticks = usToTicks(curUs);
  g_slots[_servoIndex].active = true;
  SREG = oldSREG;

  startTimer1();
  return _servoIndex;
}

void Servo::detach() {
  if (_servoIndex >= MAX_SERVOS) return;
  uint8_t oldSREG = SREG;
  cli();
  if (g_slots[_servoIndex].active && g_slots[_servoIndex].portReg) {
    *(g_slots[_servoIndex].portReg) &= (uint8_t)(~g_slots[_servoIndex].bitMask);
  }
  g_slots[_servoIndex].active = false;
  SREG = oldSREG;

  if (!anyActive()) {
    stopTimer1();
  }
}

void Servo::write(int value) {
  if (value < 200) {
    if (value < 0) value = 0;
    if (value > 180) value = 180;
    int us = (int)(_minUs + ((int32_t)value * (int32_t)(_maxUs - _minUs)) / 180L);
    writeMicroseconds(us);
  } else {
    writeMicroseconds(value);
  }
}

void Servo::writeMicroseconds(int value) {
  if (_servoIndex >= MAX_SERVOS) return;
  if (value < _minUs) value = _minUs;
  if (value > _maxUs) value = _maxUs;
  uint16_t ticks = usToTicks(value);
  uint8_t oldSREG = SREG;
  cli();
  g_slots[_servoIndex].ticks = ticks;
  SREG = oldSREG;
}

int Servo::read() {
  int us = readMicroseconds();
  if (_maxUs <= _minUs) return 0;
  return (int)(((int32_t)(us - _minUs) * 180L + (_maxUs - _minUs) / 2L) / (_maxUs - _minUs));
}

int Servo::readMicroseconds() {
  if (_servoIndex >= MAX_SERVOS) return 0;
  uint8_t oldSREG = SREG;
  cli();
  uint16_t ticks = g_slots[_servoIndex].ticks;
  SREG = oldSREG;
  return ticksToUs(ticks);
}

bool Servo::attached() {
  if (_servoIndex >= MAX_SERVOS) return false;
  return g_slots[_servoIndex].active;
}

#endif // defined(__AVR__)
