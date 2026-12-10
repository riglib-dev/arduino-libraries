// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room trapezoidal acceleration stepper motion planner.
#pragma once

#include <Arduino.h>
#include <stdint.h>

class AccelStepper {
public:
  enum MotorInterfaceType : uint8_t {
    FUNCTION = 0,
    DRIVER = 1,
    FULL2WIRE = 2,
    FULL3WIRE = 3,
    FULL4WIRE = 4,
    HALF3WIRE = 6,
    HALF4WIRE = 8,
  };

  AccelStepper(uint8_t interface = FULL4WIRE, uint8_t pin1 = 2, uint8_t pin2 = 3, uint8_t pin3 = 4,
               uint8_t pin4 = 5, bool enable = true);
  AccelStepper(void (*forward)(), void (*backward)());

  void moveTo(long absolute);
  void move(long relative);
  bool run();
  bool runSpeed();

  void setMaxSpeed(float speed);
  float maxSpeed() const { return _maxSpeed; }
  void setAcceleration(float acceleration);
  float acceleration() const { return _acceleration; }
  void setSpeed(float speed);
  float speed() const { return _speed; }

  long distanceToGo() const { return _targetPos - _currentPos; }
  long targetPosition() const { return _targetPos; }
  long currentPosition() const { return _currentPos; }
  void setCurrentPosition(long position);

  void runToPosition();
  bool runSpeedToPosition();
  void runToNewPosition(long position);
  void stop();

  void disableOutputs();
  void enableOutputs();
  void setMinPulseWidth(unsigned int minWidth) { _minPulseWidth = minWidth; }
  void setEnablePin(uint8_t enablePin = 0xFF);
  void setPinsInverted(bool directionInvert = false, bool stepInvert = false,
                       bool enableInvert = false);
  void setPinsInverted(bool pin1Invert, bool pin2Invert, bool pin3Invert, bool pin4Invert,
                       bool enableInvert);
  bool isRunning() const { return !(_speed == 0.0f && _targetPos == _currentPos); }

protected:
  void computeNewSpeed();
  void setOutputPins(uint8_t mask);
  void step(long stepPos);

private:
  uint8_t _interface;
  uint8_t _pin[4];
  uint8_t _pinInverted[4];
  uint8_t _enablePin;
  bool _enableInverted;
  void (*_forward)();
  void (*_backward)();

  long _currentPos;
  long _targetPos;
  float _speed;
  float _maxSpeed;
  float _acceleration;

  unsigned long _stepInterval;
  unsigned long _lastStepTime;
  unsigned int _minPulseWidth;
  int8_t _direction;
};
