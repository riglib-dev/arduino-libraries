// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#if defined(ARDUINO_ARCH_RENESAS)

#include "Servo.h"
#include "FspTimer.h"

namespace {

// PCLKD = 48 MHz, GPT prescaler /64 -> 750 kHz (3 ticks per 4 us, fits 20 ms in 16-bit GPT!)
constexpr uint32_t GPT_PRESC_NUM = 3U;
constexpr uint32_t GPT_PRESC_DEN = 4U;

struct ServoSlot {
  uint8_t pin;
  volatile uint16_t pulseUs;
  volatile bool active;
};

ServoSlot g_slots[MAX_SERVOS];
uint8_t g_servoCount = 0;
volatile int8_t g_channel = -1;
volatile uint32_t g_frameElapsedUs = 0;
bool g_timerEnabled = false;
FspTimer g_servoTimer;

static inline uint32_t usToTicks(uint32_t us) {
  uint32_t t = (us * GPT_PRESC_NUM) / GPT_PRESC_DEN;
  return t < 16U ? 16U : t;
}

static bool anyActive() {
  for (uint8_t i = 0; i < g_servoCount; i++) {
    if (g_slots[i].active) return true;
  }
  return false;
}

static void servoTimerCallback(timer_callback_args_t * /*p_args*/) {
  if (g_channel >= 0 && (uint8_t)g_channel < g_servoCount && g_slots[g_channel].active) {
    digitalWrite(g_slots[g_channel].pin, LOW);
  }

  g_channel++;
  while ((uint8_t)g_channel < g_servoCount && !g_slots[g_channel].active) {
    g_channel++;
  }

  if ((uint8_t)g_channel < g_servoCount) {
    ServoSlot &slot = g_slots[g_channel];
    uint16_t us = slot.pulseUs;
    digitalWrite(slot.pin, HIGH);
    g_frameElapsedUs += us;
    g_servoTimer.set_period(usToTicks(us));
    g_servoTimer.reset();
  } else {
    uint32_t remUs = (g_frameElapsedUs + 200U < REFRESH_INTERVAL)
                         ? (REFRESH_INTERVAL - g_frameElapsedUs)
                         : 1000U;
    g_frameElapsedUs = 0;
    g_channel = -1;
    g_servoTimer.set_period(usToTicks(remUs));
    g_servoTimer.reset();
  }
}

static void startServoTimer() {
  if (g_timerEnabled) return;
  uint8_t timerType = GPT_TIMER;
  int8_t ch = FspTimer::get_available_timer(timerType);
  if (ch < 0 || timerType != GPT_TIMER) {
    FspTimer::force_use_of_pwm_reserved_timer();
    timerType = GPT_TIMER;
    ch = FspTimer::get_available_timer(timerType, true);
  }
  if (ch < 0) return;

  g_channel = -1;
  g_frameElapsedUs = 0;
  if (!g_servoTimer.begin(
          TIMER_MODE_PERIODIC,
          GPT_TIMER,
          (uint8_t)ch,
          usToTicks(1000U),
          usToTicks(500U),
          TIMER_SOURCE_DIV_64,
          servoTimerCallback,
          nullptr)) {
    return;
  }
  g_servoTimer.setup_overflow_irq(12);
  if (!g_servoTimer.open()) return;
  g_servoTimer.set_period_buffer(false);
  if (!g_servoTimer.start()) return;
  g_timerEnabled = true;
}

static void stopServoTimer() {
  if (!g_timerEnabled) return;
  g_servoTimer.stop();
  g_servoTimer.end();
  g_timerEnabled = false;
  g_channel = -1;
  g_frameElapsedUs = 0;
}

} // namespace

Servo::Servo() : _servoIndex(INVALID_SERVO), _minUs(MIN_PULSE_WIDTH), _maxUs(MAX_PULSE_WIDTH) {
  if (g_servoCount < MAX_SERVOS) {
    _servoIndex = g_servoCount++;
    g_slots[_servoIndex].pin = 0;
    g_slots[_servoIndex].pulseUs = DEFAULT_PULSE_WIDTH;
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
  if (min >= max) {
    min = MIN_PULSE_WIDTH;
    max = MAX_PULSE_WIDTH;
  }
  _minUs = (int16_t)min;
  _maxUs = (int16_t)max;

  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);

  ServoSlot &slot = g_slots[_servoIndex];
  slot.pin = (uint8_t)pin;
  if (slot.pulseUs < (uint16_t)_minUs || slot.pulseUs > (uint16_t)_maxUs) {
    slot.pulseUs = DEFAULT_PULSE_WIDTH;
  }
  slot.active = true;
  startServoTimer();
  return _servoIndex;
}

void Servo::detach() {
  if (_servoIndex >= MAX_SERVOS) return;
  ServoSlot &slot = g_slots[_servoIndex];
  if (!slot.active) return;
  slot.active = false;
  digitalWrite(slot.pin, LOW);
  if (!anyActive()) {
    stopServoTimer();
  }
}

void Servo::write(int value) {
  if (value < 200) {
    if (value < 0) value = 0;
    if (value > 180) value = 180;
    value = (int)map(value, 0, 180, _minUs, _maxUs);
  }
  writeMicroseconds(value);
}

void Servo::writeMicroseconds(int value) {
  if (_servoIndex >= MAX_SERVOS) return;
  if (value < _minUs) value = _minUs;
  if (value > _maxUs) value = _maxUs;
  g_slots[_servoIndex].pulseUs = (uint16_t)value;
}

int Servo::read() {
  return (int)map(readMicroseconds() + 1, _minUs, _maxUs, 0, 180);
}

int Servo::readMicroseconds() {
  if (_servoIndex >= MAX_SERVOS) return 0;
  return (int)g_slots[_servoIndex].pulseUs;
}

bool Servo::attached() {
  if (_servoIndex >= MAX_SERVOS) return false;
  return g_slots[_servoIndex].active;
}

#endif
