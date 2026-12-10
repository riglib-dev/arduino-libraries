/*
 * Riglib Clean-Room MIT Implementation of Adafruit_MLX90614
 * Written independently from the Melexis MLX90614 SMBus/I2C datasheet.
 */
#ifndef RIGLIB_ADAFRUIT_MLX90614_H
#define RIGLIB_ADAFRUIT_MLX90614_H

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <stdint.h>

#define MLX90614_I2CADDR 0x5A

// RAM commands
#define MLX90614_RAWIR1 0x04
#define MLX90614_RAWIR2 0x05
#define MLX90614_TA 0x06
#define MLX90614_TOBJ1 0x07
#define MLX90614_TOBJ2 0x08

// EEPROM commands
#define MLX90614_TOMAX 0x20
#define MLX90614_TOMIN 0x21
#define MLX90614_PWMCTRL 0x22
#define MLX90614_TARANGE 0x23
#define MLX90614_EMISS 0x24
#define MLX90614_CONFIG 0x25
#define MLX90614_ADDR 0x2E
#define MLX90614_ID1 0x3C
#define MLX90614_ID2 0x3D
#define MLX90614_ID3 0x3E
#define MLX90614_ID4 0x3F

class Adafruit_MLX90614 {
public:
  explicit Adafruit_MLX90614(uint8_t addr = MLX90614_I2CADDR)
      : _addr(addr), _wire(&Wire) {}

  bool begin(uint8_t addr = 0, TwoWire *wire = &Wire) {
    if (addr != 0) {
      _addr = addr;
    }
    _wire = wire ? wire : &Wire;
    _wire->begin();
    uint16_t raw = read16(MLX90614_TA);
    return raw != 0xFFFF;
  }

  double readObjectTempC() { return readTemp(MLX90614_TOBJ1); }

  double readAmbientTempC() { return readTemp(MLX90614_TA); }

  double readObjectTempF() {
    double c = readObjectTempC();
    return isnan(c) ? c : (c * 9.0 / 5.0) + 32.0;
  }

  double readAmbientTempF() {
    double c = readAmbientTempC();
    return isnan(c) ? c : (c * 9.0 / 5.0) + 32.0;
  }

  uint16_t readEmissivityReg() { return read16(MLX90614_EMISS); }

  double readEmissivity() {
    uint16_t ereg = readEmissivityReg();
    if (ereg == 0xFFFF && !_lastReadOk) {
      return NAN;
    }
    return ((double)ereg) / 65535.0;
  }

  void writeEmissivityReg(uint16_t ereg) {
    write16(MLX90614_EMISS, 0);
    delay(10);
    write16(MLX90614_EMISS, ereg);
    delay(10);
  }

  void writeEmissivity(double emissivity) {
    if (emissivity < 0.1) emissivity = 0.1;
    if (emissivity > 1.0) emissivity = 1.0;
    uint16_t ereg = (uint16_t)(65535.0 * emissivity + 0.5);
    writeEmissivityReg(ereg);
  }

  uint16_t read16(uint8_t reg) {
    _lastReadOk = false;
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) {
      return 0xFFFF;
    }
    if (_wire->requestFrom(_addr, (uint8_t)3) < 3) {
      return 0xFFFF;
    }
    uint8_t lsb = (uint8_t)_wire->read();
    uint8_t msb = (uint8_t)_wire->read();
    uint8_t pec = (uint8_t)_wire->read();
    uint8_t frame[5] = {
      (uint8_t)(_addr << 1),
      reg,
      (uint8_t)((_addr << 1) | 1U),
      lsb,
      msb
    };
    if (crc8(frame, 5) != pec) {
      return 0xFFFF;
    }
    _lastReadOk = true;
    return (uint16_t)(((uint16_t)msb << 8) | lsb);
  }

  void write16(uint8_t reg, uint16_t value) {
    uint8_t lsb = (uint8_t)(value & 0xFF);
    uint8_t msb = (uint8_t)((value >> 8) & 0xFF);
    uint8_t frame[4] = { (uint8_t)(_addr << 1), reg, lsb, msb };
    uint8_t pec = crc8(frame, 4);
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->write(lsb);
    _wire->write(msb);
    _wire->write(pec);
    _wire->endTransmission();
  }

private:
  double readTemp(uint8_t reg) {
    uint16_t raw = read16(reg);
    if (!_lastReadOk || (raw & 0x8000U) != 0) {
      return NAN;
    }
    return ((double)raw * 0.02) - 273.15;
  }

  static uint8_t crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; ++i) {
      crc ^= data[i];
      for (uint8_t b = 0; b < 8; ++b) {
        crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x07U) : (uint8_t)(crc << 1);
      }
    }
    return crc;
  }

  uint8_t _addr;
  TwoWire *_wire;
  bool _lastReadOk = false;
};

#endif
