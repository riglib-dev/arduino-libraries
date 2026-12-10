// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "GY521.h"
#include <math.h>

namespace {
constexpr float RAD_TO_DEG_F = 57.2957795f;
constexpr float ACCEL_SCALES[4] = {1.0f / 16384.0f, 1.0f / 8192.0f, 1.0f / 4096.0f, 1.0f / 2048.0f};
constexpr float GYRO_SCALES[4] = {1.0f / 131.0f, 1.0f / 65.5f, 1.0f / 32.8f, 1.0f / 16.4f};
} // namespace

GY521::GY521(uint8_t address, TwoWire *wire)
    : axe(0.0f),
      aye(0.0f),
      aze(0.0f),
      gxe(0.0f),
      gye(0.0f),
      gze(0.0f),
      _address(address),
      _wire(wire ? wire : &Wire),
      _throttle(true),
      _throttleTime(10),
      _lastTime(0),
      _lastMicros(0),
      _error(GY521_OK),
      _afs(0),
      _raw2g(ACCEL_SCALES[0]),
      _gfs(0),
      _raw2dps(GYRO_SCALES[0]),
      _ax(0.0f),
      _ay(0.0f),
      _az(0.0f),
      _aax(0.0f),
      _aay(0.0f),
      _aaz(0.0f),
      _gx(0.0f),
      _gy(0.0f),
      _gz(0.0f),
      _pitch(0.0f),
      _roll(0.0f),
      _yaw(0.0f),
      _temperature(0.0f) {}

bool GY521::begin() {
  if (!isConnected()) {
    _error = GY521_ERROR_NOT_CONNECTED;
    return false;
  }
  return wakeup();
}

bool GY521::isConnected() {
  _wire->beginTransmission(_address);
  return _wire->endTransmission() == 0;
}

void GY521::reset() {
  setRegister(GY521_PWR_MGMT_1, 0x80);
  delay(10);
  wakeup();
  setAccelSensitivity(0);
  setGyroSensitivity(0);
  axe = aye = aze = 0.0f;
  gxe = gye = gze = 0.0f;
  _pitch = _roll = _yaw = 0.0f;
  _lastTime = 0;
  _lastMicros = 0;
}

bool GY521::wakeup() {
  uint8_t status = setRegister(GY521_PWR_MGMT_1, 0x00);
  if (status != 0) {
    _error = GY521_ERROR_WRITE;
    return false;
  }
  _error = GY521_OK;
  return true;
}

bool GY521::setAccelSensitivity(uint8_t as) {
  _afs = as & 0x03U;
  _raw2g = ACCEL_SCALES[_afs];
  uint8_t val = (uint8_t)(_afs << 3);
  if (setRegister(GY521_ACCEL_CONFIG, val) != 0) {
    _error = GY521_ERROR_WRITE;
    return false;
  }
  _error = GY521_OK;
  return true;
}

uint8_t GY521::getAccelSensitivity() {
  uint8_t reg = getRegister(GY521_ACCEL_CONFIG);
  _afs = (uint8_t)((reg >> 3) & 0x03U);
  _raw2g = ACCEL_SCALES[_afs];
  return _afs;
}

bool GY521::setGyroSensitivity(uint8_t gs) {
  _gfs = gs & 0x03U;
  _raw2dps = GYRO_SCALES[_gfs];
  uint8_t val = (uint8_t)(_gfs << 3);
  if (setRegister(GY521_GYRO_CONFIG, val) != 0) {
    _error = GY521_ERROR_WRITE;
    return false;
  }
  _error = GY521_OK;
  return true;
}

uint8_t GY521::getGyroSensitivity() {
  uint8_t reg = getRegister(GY521_GYRO_CONFIG);
  _gfs = (uint8_t)((reg >> 3) & 0x03U);
  _raw2dps = GYRO_SCALES[_gfs];
  return _gfs;
}

int16_t GY521::readInt16() {
  uint8_t hi = (uint8_t)_wire->read();
  uint8_t lo = (uint8_t)_wire->read();
  return (int16_t)(((uint16_t)hi << 8) | lo);
}

int16_t GY521::read() {
  uint32_t nowMs = millis();
  if (_throttle && _lastTime != 0 && (uint32_t)(nowMs - _lastTime) < _throttleTime) {
    return GY521_THROTTLED;
  }

  _wire->beginTransmission(_address);
  _wire->write(GY521_ACCEL_XOUT_H);
  if (_wire->endTransmission(false) != 0) {
    _error = GY521_ERROR_WRITE;
    return _error;
  }

  uint8_t n = _wire->requestFrom(_address, (uint8_t)14);
  if (n != 14) {
    _error = GY521_ERROR_READ;
    return _error;
  }

  int16_t rawAx = readInt16();
  int16_t rawAy = readInt16();
  int16_t rawAz = readInt16();
  int16_t rawTemp = readInt16();
  int16_t rawGx = readInt16();
  int16_t rawGy = readInt16();
  int16_t rawGz = readInt16();

  _ax = (float)rawAx * _raw2g - axe;
  _ay = (float)rawAy * _raw2g - aye;
  _az = (float)rawAz * _raw2g - aze;
  _temperature = (float)rawTemp / 340.0f + 36.53f;
  _gx = (float)rawGx * _raw2dps - gxe;
  _gy = (float)rawGy * _raw2dps - gye;
  _gz = (float)rawGz * _raw2dps - gze;

  // Compute tilt angles from accelerometer vector
  _aax = atan2f(_ay, sqrtf(_ax * _ax + _az * _az)) * RAD_TO_DEG_F;
  _aay = atan2f(-_ax, sqrtf(_ay * _ay + _az * _az)) * RAD_TO_DEG_F;
  _aaz = atan2f(sqrtf(_ax * _ax + _ay * _ay), _az) * RAD_TO_DEG_F;

  uint32_t nowUs = micros();
  if (_lastMicros != 0) {
    float dt = (float)((uint32_t)(nowUs - _lastMicros)) * 1e-6f;
    _roll = 0.96f * (_roll + _gx * dt) + 0.04f * _aax;
    _pitch = 0.96f * (_pitch + _gy * dt) + 0.04f * _aay;
    _yaw += _gz * dt;
  } else {
    _roll = _aax;
    _pitch = _aay;
    _yaw = 0.0f;
  }
  _lastMicros = nowUs;
  _lastTime = nowMs;
  _error = GY521_OK;
  return GY521_OK;
}

int16_t GY521::readAccel() {
  _wire->beginTransmission(_address);
  _wire->write(GY521_ACCEL_XOUT_H);
  if (_wire->endTransmission(false) != 0) {
    _error = GY521_ERROR_WRITE;
    return _error;
  }
  if (_wire->requestFrom(_address, (uint8_t)6) != 6) {
    _error = GY521_ERROR_READ;
    return _error;
  }
  _ax = (float)readInt16() * _raw2g - axe;
  _ay = (float)readInt16() * _raw2g - aye;
  _az = (float)readInt16() * _raw2g - aze;
  _error = GY521_OK;
  return GY521_OK;
}

int16_t GY521::readGyro() {
  _wire->beginTransmission(_address);
  _wire->write(GY521_GYRO_XOUT_H);
  if (_wire->endTransmission(false) != 0) {
    _error = GY521_ERROR_WRITE;
    return _error;
  }
  if (_wire->requestFrom(_address, (uint8_t)6) != 6) {
    _error = GY521_ERROR_READ;
    return _error;
  }
  _gx = (float)readInt16() * _raw2dps - gxe;
  _gy = (float)readInt16() * _raw2dps - gye;
  _gz = (float)readInt16() * _raw2dps - gze;
  _error = GY521_OK;
  return GY521_OK;
}

int16_t GY521::readTemperature() {
  _wire->beginTransmission(_address);
  _wire->write(GY521_TEMP_OUT_H);
  if (_wire->endTransmission(false) != 0) {
    _error = GY521_ERROR_WRITE;
    return _error;
  }
  if (_wire->requestFrom(_address, (uint8_t)2) != 2) {
    _error = GY521_ERROR_READ;
    return _error;
  }
  _temperature = (float)readInt16() / 340.0f + 36.53f;
  _error = GY521_OK;
  return GY521_OK;
}

void GY521::calibrate(uint16_t times) {
  if (times == 0) return;
  bool prevThrottle = _throttle;
  _throttle = false;
  axe = aye = aze = 0.0f;
  gxe = gye = gze = 0.0f;

  float sax = 0.0f, say = 0.0f, saz = 0.0f;
  float sgx = 0.0f, sgy = 0.0f, sgz = 0.0f;
  uint16_t valid = 0;
  for (uint16_t i = 0; i < times; i++) {
    if (read() == GY521_OK) {
      sax += _ax;
      say += _ay;
      saz += _az;
      sgx += _gx;
      sgy += _gy;
      sgz += _gz;
      valid++;
    }
  }
  if (valid > 0) {
    float inv = 1.0f / (float)valid;
    axe = sax * inv;
    aye = say * inv;
    aze = saz * inv - 1.0f;
    gxe = sgx * inv;
    gye = sgy * inv;
    gze = sgz * inv;
  }
  _throttle = prevThrottle;
}

uint8_t GY521::setRegister(uint8_t reg, uint8_t value) {
  _wire->beginTransmission(_address);
  _wire->write(reg);
  _wire->write(value);
  return _wire->endTransmission();
}

uint8_t GY521::getRegister(uint8_t reg) {
  _wire->beginTransmission(_address);
  _wire->write(reg);
  if (_wire->endTransmission(false) != 0) {
    _error = GY521_ERROR_WRITE;
    return 0;
  }
  if (_wire->requestFrom(_address, (uint8_t)1) != 1) {
    _error = GY521_ERROR_READ;
    return 0;
  }
  return (uint8_t)_wire->read();
}
