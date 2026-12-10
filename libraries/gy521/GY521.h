// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>
#include "GY521_registers.h"

#define GY521_LIB_VERSION (F("0.6.1"))

#define GY521_THROTTLED 1
#define GY521_OK 0
#define GY521_ERROR_READ -1
#define GY521_ERROR_WRITE -2
#define GY521_ERROR_NOT_CONNECTED -3

class GY521 {
public:
  GY521(uint8_t address = 0x68, TwoWire *wire = &Wire);

  bool begin();
  bool isConnected();
  void reset();
  bool wakeup();

  void setThrottle(bool throttle = true) { _throttle = throttle; }
  bool getThrottle() const { return _throttle; }
  void setThrottleTime(uint16_t ti) { _throttleTime = ti; }
  uint16_t getThrottleTime() const { return _throttleTime; }

  bool setAccelSensitivity(uint8_t as);
  uint8_t getAccelSensitivity();
  bool setGyroSensitivity(uint8_t gs);
  uint8_t getGyroSensitivity();

  int16_t read();
  int16_t readAccel();
  int16_t readGyro();
  int16_t readTemperature();

  void calibrate(uint16_t times);

  float getAccelX() const { return _ax; }
  float getAccelY() const { return _ay; }
  float getAccelZ() const { return _az; }
  float getAngleX() const { return _aax; }
  float getAngleY() const { return _aay; }
  float getAngleZ() const { return _aaz; }
  float getAccelAngleX() const { return _aax; }
  float getAccelAngleY() const { return _aay; }
  float getAccelAngleZ() const { return _aaz; }

  float getTemperature() const { return _temperature; }

  float getGyroX() const { return _gx; }
  float getGyroY() const { return _gy; }
  float getGyroZ() const { return _gz; }

  float getPitch() const { return _pitch; }
  float getRoll() const { return _roll; }
  float getYaw() const { return _yaw; }

  uint32_t lastTime() const { return _lastTime; }
  int16_t getError() const { return _error; }
  uint8_t getAddress() const { return _address; }

  uint8_t setRegister(uint8_t reg, uint8_t value);
  uint8_t getRegister(uint8_t reg);

  // Public calibration offsets (standard GY521 interface)
  float axe;
  float aye;
  float aze;
  float gxe;
  float gye;
  float gze;

private:
  int16_t readInt16();

  uint8_t _address;
  TwoWire *_wire;
  bool _throttle;
  uint16_t _throttleTime;
  uint32_t _lastTime;
  uint32_t _lastMicros;
  int16_t _error;

  uint8_t _afs;
  float _raw2g;
  uint8_t _gfs;
  float _raw2dps;

  float _ax, _ay, _az;
  float _aax, _aay, _aaz;
  float _gx, _gy, _gz;
  float _pitch, _roll, _yaw;
  float _temperature;
};
