// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room Bosch BME280 I2C barometric environment sensor driver (datasheet §4.2.3).
#pragma once

#include <Adafruit_Sensor.h>
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <stdint.h>

#define BME280_ADDRESS (0x77)
#define BME280_ADDRESS_ALTERNATE (0x76)

class Adafruit_BME280 {
public:
  enum sensor_sampling : uint8_t {
    SAMPLING_NONE = 0x00,
    SAMPLING_X1 = 0x01,
    SAMPLING_X2 = 0x02,
    SAMPLING_X4 = 0x03,
    SAMPLING_X8 = 0x04,
    SAMPLING_X16 = 0x05,
  };

  enum sensor_mode : uint8_t {
    MODE_SLEEP = 0x00,
    MODE_FORCED = 0x01,
    MODE_NORMAL = 0x03,
  };

  enum sensor_filter : uint8_t {
    FILTER_OFF = 0x00,
    FILTER_X2 = 0x01,
    FILTER_X4 = 0x02,
    FILTER_X8 = 0x03,
    FILTER_X16 = 0x04,
  };

  enum standby_duration : uint8_t {
    STANDBY_MS_0_5 = 0x00,
    STANDBY_MS_10 = 0x06,
    STANDBY_MS_20 = 0x07,
    STANDBY_MS_62_5 = 0x01,
    STANDBY_MS_125 = 0x02,
    STANDBY_MS_250 = 0x03,
    STANDBY_MS_500 = 0x04,
    STANDBY_MS_1000 = 0x05,
  };

  Adafruit_BME280() = default;

  bool begin(uint8_t addr = BME280_ADDRESS, TwoWire *theWire = &Wire) {
    _wire = theWire ? theWire : &Wire;
    _addr = addr;
    _wire->begin();
    _sensorId = read8(0xD0);
    if (_sensorId != 0x60 && _sensorId != 0x58) {
      return false;
    }
    write8(0xE0, 0xB6); // soft reset
    delay(5);
    readCoefficients();
    setSampling();
    return true;
  }

  void setSampling(sensor_mode mode = MODE_NORMAL, sensor_sampling tempSampling = SAMPLING_X16,
                   sensor_sampling pressSampling = SAMPLING_X16,
                   sensor_sampling humSampling = SAMPLING_X16, sensor_filter filter = FILTER_OFF,
                   standby_duration duration = STANDBY_MS_0_5) {
    _ctrlHum = (uint8_t)(humSampling & 0x07);
    _config = (uint8_t)(((duration & 0x07) << 5) | ((filter & 0x07) << 2));
    _ctrlMeas = (uint8_t)(((tempSampling & 0x07) << 5) | ((pressSampling & 0x07) << 2) | (mode & 0x03));
    write8(0xF4, MODE_SLEEP);
    write8(0xF2, _ctrlHum);
    write8(0xF5, _config);
    write8(0xF4, _ctrlMeas);
  }

  bool takeForcedMeasurement() {
    if ((_ctrlMeas & 0x03) != MODE_FORCED) return false;
    write8(0xF4, _ctrlMeas);
    for (uint8_t i = 0; i < 50; i++) {
      if ((read8(0xF3) & 0x08) == 0) return true;
      delay(1);
    }
    return true;
  }

  float readTemperature() {
    int32_t adcT = read20(0xFA);
    if (adcT == 0x80000L) return NAN;
    double var1 = ((double)adcT / 16384.0 - (double)_digT1 / 1024.0) * (double)_digT2;
    double dt = (double)adcT / 131072.0 - (double)_digT1 / 8192.0;
    double var2 = dt * dt * (double)_digT3;
    _tFine = var1 + var2;
    return (float)(_tFine / 5120.0);
  }

  float readPressure() {
    readTemperature();
    int32_t adcP = read20(0xF7);
    if (adcP == 0x80000L) return NAN;
    double var1 = _tFine / 2.0 - 64000.0;
    double var2 = (var1 * var1 * (double)_digP6) / 32768.0;
    var2 += var1 * (double)_digP5 * 2.0;
    var2 = var2 / 4.0 + (double)_digP4 * 65536.0;
    var1 = (((double)_digP3 * var1 * var1) / 524288.0 + (double)_digP2 * var1) / 524288.0;
    var1 = (1.0 + var1 / 32768.0) * (double)_digP1;
    if (var1 == 0.0) return 0.0f;
    double p = 1048576.0 - (double)adcP;
    p = ((p - var2 / 4096.0) * 6250.0) / var1;
    var1 = ((double)_digP9 * p * p) / 2147483648.0;
    var2 = (p * (double)_digP8) / 32768.0;
    p += (var1 + var2 + (double)_digP7) / 16.0;
    return (float)p;
  }

  float readHumidity() {
    readTemperature();
    int32_t adcH = read16BE(0xFD);
    if (adcH == 0x8000L) return NAN;
    double h = _tFine - 76800.0;
    h = ((double)adcH - ((double)_digH4 * 64.0 + ((double)_digH5 / 16384.0) * h)) *
        (((double)_digH2 / 65536.0) *
         (1.0 + ((double)_digH6 / 67108864.0) * h * (1.0 + ((double)_digH3 / 67108864.0) * h)));
    h *= 1.0 - ((double)_digH1 * h) / 524288.0;
    if (h > 100.0) h = 100.0;
    if (h < 0.0) h = 0.0;
    return (float)h;
  }

  float readAltitude(float seaLevelHpa) {
    float atmospheric = readPressure() / 100.0f;
    return 44330.0f * (1.0f - powf(atmospheric / seaLevelHpa, 0.1903f));
  }

  float seaLevelForAltitude(float altitude, float atmospheric) const {
    return atmospheric / powf(1.0f - (altitude / 44330.0f), 5.255f);
  }

  uint32_t sensorID() const { return _sensorId; }

private:
  void write8(uint8_t reg, uint8_t val) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->write(val);
    _wire->endTransmission();
  }

  uint8_t read8(uint8_t reg) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->endTransmission();
    if (_wire->requestFrom((int)_addr, 1) < 1) return 0;
    return (uint8_t)_wire->read();
  }

  void readBytes(uint8_t reg, uint8_t *buf, uint8_t len) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->endTransmission();
    uint8_t got = (uint8_t)_wire->requestFrom((int)_addr, (int)len);
    for (uint8_t i = 0; i < len; i++) {
      buf[i] = i < got ? (uint8_t)_wire->read() : 0;
    }
  }

  uint16_t read16BE(uint8_t reg) {
    uint8_t b[2];
    readBytes(reg, b, 2);
    return ((uint16_t)b[0] << 8) | b[1];
  }

  int32_t read20(uint8_t reg) {
    uint8_t b[3];
    readBytes(reg, b, 3);
    return (int32_t)(((uint32_t)b[0] << 12) | ((uint32_t)b[1] << 4) | ((uint32_t)b[2] >> 4));
  }

  void readCoefficients() {
    uint8_t c0[26];
    readBytes(0x88, c0, 26);
    _digT1 = (uint16_t)(c0[0] | ((uint16_t)c0[1] << 8));
    _digT2 = (int16_t)(c0[2] | ((uint16_t)c0[3] << 8));
    _digT3 = (int16_t)(c0[4] | ((uint16_t)c0[5] << 8));
    _digP1 = (uint16_t)(c0[6] | ((uint16_t)c0[7] << 8));
    _digP2 = (int16_t)(c0[8] | ((uint16_t)c0[9] << 8));
    _digP3 = (int16_t)(c0[10] | ((uint16_t)c0[11] << 8));
    _digP4 = (int16_t)(c0[12] | ((uint16_t)c0[13] << 8));
    _digP5 = (int16_t)(c0[14] | ((uint16_t)c0[15] << 8));
    _digP6 = (int16_t)(c0[16] | ((uint16_t)c0[17] << 8));
    _digP7 = (int16_t)(c0[18] | ((uint16_t)c0[19] << 8));
    _digP8 = (int16_t)(c0[20] | ((uint16_t)c0[21] << 8));
    _digP9 = (int16_t)(c0[22] | ((uint16_t)c0[23] << 8));
    _digH1 = c0[25];

    uint8_t c1[7];
    readBytes(0xE1, c1, 7);
    _digH2 = (int16_t)(c1[0] | ((uint16_t)c1[1] << 8));
    _digH3 = c1[2];
    _digH4 = (int16_t)(((int16_t)(int8_t)c1[3] << 4) | (c1[4] & 0x0F));
    _digH5 = (int16_t)(((int16_t)(int8_t)c1[5] << 4) | ((c1[4] >> 4) & 0x0F));
    _digH6 = (int8_t)c1[6];
  }

  TwoWire *_wire = &Wire;
  uint8_t _addr = BME280_ADDRESS;
  uint8_t _sensorId = 0;
  uint8_t _ctrlHum = 0;
  uint8_t _ctrlMeas = 0;
  uint8_t _config = 0;
  double _tFine = 0.0;

  uint16_t _digT1 = 0;
  int16_t _digT2 = 0, _digT3 = 0;
  uint16_t _digP1 = 0;
  int16_t _digP2 = 0, _digP3 = 0, _digP4 = 0, _digP5 = 0, _digP6 = 0, _digP7 = 0, _digP8 = 0, _digP9 = 0;
  uint8_t _digH1 = 0, _digH3 = 0;
  int16_t _digH2 = 0, _digH4 = 0, _digH5 = 0;
  int8_t _digH6 = 0;
};
