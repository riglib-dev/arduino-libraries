// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "AccelStepper.h"
#include <math.h>

namespace {
constexpr uint8_t FULL2_SEQ[4] = {0x00, 0x01, 0x03, 0x02};
constexpr uint8_t FULL3_SEQ[3] = {0x01, 0x02, 0x04};
constexpr uint8_t FULL4_SEQ[4] = {0x05, 0x06, 0x0A, 0x09};
constexpr uint8_t HALF3_SEQ[6] = {0x01, 0x03, 0x02, 0x06, 0x04, 0x05};
constexpr uint8_t HALF4_SEQ[8] = {0x01, 0x05, 0x04, 0x06, 0x02, 0x0A, 0x08, 0x09};
} // namespace

AccelStepper::AccelStepper(uint8_t interface, uint8_t pin1, uint8_t pin2, uint8_t pin3,
                           uint8_t pin4, bool enable)
    : _interface(interface),
      _enablePin(0xFF),
      _enableInverted(false),
      _forward(nullptr),
      _backward(nullptr),
      _currentPos(0),
      _targetPos(0),
      _speed(0.0f),
      _maxSpeed(1.0f),
      _acceleration(1.0f),
      _stepInterval(0),
      _lastStepTime(0),
      _minPulseWidth(20),
      _direction(1) {
  _pin[0] = pin1;
  _pin[1] = pin2;
  _pin[2] = pin3;
  _pin[3] = pin4;
  for (uint8_t i = 0; i < 4; i++) _pinInverted[i] = 0;
  if (enable) enableOutputs();
}

AccelStepper::AccelStepper(void (*forward)(), void (*backward)())
    : _interface(FUNCTION),
      _enablePin(0xFF),
      _enableInverted(false),
      _forward(forward),
      _backward(backward),
      _currentPos(0),
      _targetPos(0),
      _speed(0.0f),
      _maxSpeed(1.0f),
      _acceleration(1.0f),
      _stepInterval(0),
      _lastStepTime(0),
      _minPulseWidth(20),
      _direction(1) {
  for (uint8_t i = 0; i < 4; i++) {
    _pin[i] = 0;
    _pinInverted[i] = 0;
  }
}

void AccelStepper::setMaxSpeed(float speed) {
  if (speed < 0.0f) speed = -speed;
  if (speed < 0.001f) speed = 0.001f;
  _maxSpeed = speed;
  computeNewSpeed();
}

void AccelStepper::setAcceleration(float acceleration) {
  if (acceleration < 0.0f) acceleration = -acceleration;
  if (acceleration < 0.001f) acceleration = 0.001f;
  _acceleration = acceleration;
  computeNewSpeed();
}

void AccelStepper::setSpeed(float speed) {
  if (speed > _maxSpeed) speed = _maxSpeed;
  if (speed < -_maxSpeed) speed = -_maxSpeed;
  _speed = speed;
  if (fabsf(_speed) < 0.001f) {
    _stepInterval = 0;
  } else {
    _direction = (_speed > 0.0f) ? 1 : -1;
    _stepInterval = (unsigned long)(1000000.0f / fabsf(_speed));
  }
}

void AccelStepper::setCurrentPosition(long position) {
  _targetPos = _currentPos = position;
  _speed = 0.0f;
  _stepInterval = 0;
}

void AccelStepper::moveTo(long absolute) {
  if (_targetPos != absolute) {
    _targetPos = absolute;
    computeNewSpeed();
  }
}

void AccelStepper::move(long relative) {
  moveTo(_currentPos + relative);
}

void AccelStepper::stop() {
  if (_speed == 0.0f) return;
  long stepsToStop = (long)((_speed * _speed) / (2.0f * _acceleration)) + 1L;
  move(_speed > 0.0f ? stepsToStop : -stepsToStop);
}

void AccelStepper::computeNewSpeed() {
  long dist = _targetPos - _currentPos;
  if (dist == 0) {
    _speed = 0.0f;
    _stepInterval = 0;
    return;
  }

  int8_t desiredDir = dist > 0 ? 1 : -1;
  long absDist = dist > 0 ? dist : -dist;

  // Determine velocity target for the next step using kinematic relation v^2 = 2 * a * s
  float dtSec = (_stepInterval > 0) ? ((float)_stepInterval / 1000000.0f)
                                    : sqrtf(2.0f / _acceleration);
  float stoppingDist = (_speed * _speed) / (2.0f * _acceleration);

  float nextSpeed = _speed;
  if (fabsf(_speed) < 0.001f) {
    // First step from standstill: initial speed = sqrt(2 * a) * 0.676
    float v0 = sqrtf(2.0f * _acceleration) * 0.676f;
    if (v0 > _maxSpeed) v0 = _maxSpeed;
    nextSpeed = (float)desiredDir * v0;
  } else {
    bool movingTowardTarget = (_speed > 0.0f && desiredDir > 0) || (_speed < 0.0f && desiredDir < 0);
    if (!movingTowardTarget || stoppingDist >= (float)absDist) {
      // Decelerate toward 0
      float decel = _acceleration * dtSec;
      if (fabsf(_speed) <= decel) {
        nextSpeed = (float)desiredDir * fminf(_maxSpeed, sqrtf(2.0f * _acceleration) * 0.676f);
      } else {
        nextSpeed = (_speed > 0.0f) ? (_speed - decel) : (_speed + decel);
      }
    } else {
      // Accelerate toward desiredDir * _maxSpeed
      nextSpeed = _speed + (float)desiredDir * _acceleration * dtSec;
      if (nextSpeed > _maxSpeed) nextSpeed = _maxSpeed;
      if (nextSpeed < -_maxSpeed) nextSpeed = -_maxSpeed;
    }
  }

  // Clamp velocity so remaining distance does not overshoot sharply on final steps
  float maxArrivalSpeed = sqrtf(2.0f * _acceleration * (float)absDist);
  if (maxArrivalSpeed < 1.0f) maxArrivalSpeed = 1.0f;
  if (fabsf(nextSpeed) > maxArrivalSpeed && fabsf(nextSpeed) > sqrtf(2.0f * _acceleration)) {
    nextSpeed = (nextSpeed >= 0.0f ? 1.0f : -1.0f) * maxArrivalSpeed;
  }

  _speed = nextSpeed;
  _direction = (_speed >= 0.0f) ? 1 : -1;
  float mag = fabsf(_speed);
  if (mag < 0.001f) {
    _stepInterval = 0;
  } else {
    _stepInterval = (unsigned long)(1000000.0f / mag);
  }
}

bool AccelStepper::runSpeed() {
  if (_stepInterval == 0) return false;
  unsigned long now = micros();
  if ((unsigned long)(now - _lastStepTime) < _stepInterval) return false;

  if (_direction > 0) {
    _currentPos += 1;
  } else {
    _currentPos -= 1;
  }
  step(_currentPos);
  _lastStepTime = now;
  return true;
}

bool AccelStepper::run() {
  if (_targetPos == _currentPos && _speed == 0.0f) return false;
  if (_stepInterval == 0) computeNewSpeed();
  if (runSpeed()) {
    computeNewSpeed();
  }
  return _speed != 0.0f || _targetPos != _currentPos;
}

void AccelStepper::runToPosition() {
  while (run()) {
    yield();
  }
}

bool AccelStepper::runSpeedToPosition() {
  if (_targetPos == _currentPos) return false;
  if (_targetPos > _currentPos) {
    _direction = 1;
  } else {
    _direction = -1;
  }
  return runSpeed();
}

void AccelStepper::runToNewPosition(long position) {
  moveTo(position);
  runToPosition();
}

void AccelStepper::setOutputPins(uint8_t mask) {
  uint8_t count = 0;
  if (_interface == FULL2WIRE) count = 2;
  else if (_interface == FULL3WIRE || _interface == HALF3WIRE) count = 3;
  else if (_interface == FULL4WIRE || _interface == HALF4WIRE) count = 4;

  for (uint8_t i = 0; i < count; i++) {
    bool on = (mask & (1U << i)) != 0;
    digitalWrite(_pin[i], (on ^ (_pinInverted[i] != 0)) ? HIGH : LOW);
  }
}

void AccelStepper::step(long stepPos) {
  switch (_interface) {
    case FUNCTION:
      if (_direction > 0) {
        if (_forward) _forward();
      } else {
        if (_backward) _backward();
      }
      break;
    case DRIVER: {
      // pin[0] = STEP, pin[1] = DIR
      bool dirHigh = (_direction > 0) ^ (_pinInverted[1] != 0);
      digitalWrite(_pin[1], dirHigh ? HIGH : LOW);
      digitalWrite(_pin[0], _pinInverted[0] ? LOW : HIGH);
      delayMicroseconds(_minPulseWidth);
      digitalWrite(_pin[0], _pinInverted[0] ? HIGH : LOW);
      break;
    }
    case FULL2WIRE:
      setOutputPins(FULL2_SEQ[(unsigned long)stepPos & 0x03UL]);
      break;
    case FULL3WIRE: {
      long m = stepPos % 3L;
      if (m < 0) m += 3L;
      setOutputPins(FULL3_SEQ[m]);
      break;
    }
    case FULL4WIRE:
      setOutputPins(FULL4_SEQ[(unsigned long)stepPos & 0x03UL]);
      break;
    case HALF3WIRE: {
      long m = stepPos % 6L;
      if (m < 0) m += 6L;
      setOutputPins(HALF3_SEQ[m]);
      break;
    }
    case HALF4WIRE:
      setOutputPins(HALF4_SEQ[(unsigned long)stepPos & 0x07UL]);
      break;
    default:
      break;
  }
}

void AccelStepper::enableOutputs() {
  if (_interface == FUNCTION) return;
  uint8_t count = (_interface == DRIVER || _interface == FULL2WIRE)
                      ? 2
                      : ((_interface == FULL3WIRE || _interface == HALF3WIRE) ? 3 : 4);
  for (uint8_t i = 0; i < count; i++) {
    pinMode(_pin[i], OUTPUT);
  }
  if (_enablePin != 0xFF) {
    pinMode(_enablePin, OUTPUT);
    digitalWrite(_enablePin, _enableInverted ? LOW : HIGH);
  }
}

void AccelStepper::disableOutputs() {
  if (_interface == FUNCTION) return;
  setOutputPins(0);
  if (_enablePin != 0xFF) {
    pinMode(_enablePin, OUTPUT);
    digitalWrite(_enablePin, _enableInverted ? HIGH : LOW);
  }
}

void AccelStepper::setEnablePin(uint8_t enablePin) {
  _enablePin = enablePin;
  if (_enablePin != 0xFF) {
    pinMode(_enablePin, OUTPUT);
    digitalWrite(_enablePin, _enableInverted ? LOW : HIGH);
  }
}

void AccelStepper::setPinsInverted(bool directionInvert, bool stepInvert, bool enableInvert) {
  _pinInverted[0] = stepInvert ? 1 : 0;
  _pinInverted[1] = directionInvert ? 1 : 0;
  _enableInverted = enableInvert;
}

void AccelStepper::setPinsInverted(bool pin1Invert, bool pin2Invert, bool pin3Invert,
                                   bool pin4Invert, bool enableInvert) {
  _pinInverted[0] = pin1Invert ? 1 : 0;
  _pinInverted[1] = pin2Invert ? 1 : 0;
  _pinInverted[2] = pin3Invert ? 1 : 0;
  _pinInverted[3] = pin4Invert ? 1 : 0;
  _enableInverted = enableInvert;
}
