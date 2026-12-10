/*
 * Riglib Clean-Room MIT Implementation of Adafruit_TCS34725
 * Written independently from the AMS TCS34725 RGBC color sensor datasheet.
 */
#ifndef RIGLIB_ADAFRUIT_TCS34725_H
#define RIGLIB_ADAFRUIT_TCS34725_H

#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include <stdint.h>

#define TCS34725_ADDRESS (0x29)
#define TCS34725_COMMAND_BIT (0x80)
#define TCS34725_COMMAND_AUTO_INC (0xA0)

#define TCS34725_ENABLE (0x00)
#define TCS34725_ENABLE_AIEN (0x10)
#define TCS34725_ENABLE_WEN (0x08)
#define TCS34725_ENABLE_AEN (0x02)
#define TCS34725_ENABLE_PON (0x01)
#define TCS34725_ATIME (0x01)
#define TCS34725_WTIME (0x03)
#define TCS34725_AILTL (0x04)
#define TCS34725_AILTH (0x05)
#define TCS34725_AIHTL (0x06)
#define TCS34725_AIHTH (0x07)
#define TCS34725_PERS (0x0C)
#define TCS34725_CONFIG (0x0D)
#define TCS34725_CONFIG_WLONG (0x02)
#define TCS34725_CONTROL (0x0F)
#define TCS34725_ID (0x12)
#define TCS34725_STATUS (0x13)
#define TCS34725_STATUS_AINT (0x10)
#define TCS34725_STATUS_AVALID (0x01)
#define TCS34725_CDATAL (0x14)
#define TCS34725_CDATAH (0x15)
#define TCS34725_RDATAL (0x16)
#define TCS34725_RDATAH (0x17)
#define TCS34725_GDATAL (0x18)
#define TCS34725_GDATAH (0x19)
#define TCS34725_BDATAL (0x1A)
#define TCS34725_BDATAH (0x1B)

#define TCS34725_INTEGRATIONTIME_2_4MS (0xFF)
#define TCS34725_INTEGRATIONTIME_24MS (0xF6)
#define TCS34725_INTEGRATIONTIME_50MS (0xEB)
#define TCS34725_INTEGRATIONTIME_60MS (0xE7)
#define TCS34725_INTEGRATIONTIME_101MS (0xD6)
#define TCS34725_INTEGRATIONTIME_120MS (0xCE)
#define TCS34725_INTEGRATIONTIME_154MS (0xC0)
#define TCS34725_INTEGRATIONTIME_180MS (0xB5)
#define TCS34725_INTEGRATIONTIME_199MS (0xAD)
#define TCS34725_INTEGRATIONTIME_240MS (0x9C)
#define TCS34725_INTEGRATIONTIME_300MS (0x83)
#define TCS34725_INTEGRATIONTIME_360MS (0x6A)
#define TCS34725_INTEGRATIONTIME_401MS (0x59)
#define TCS34725_INTEGRATIONTIME_420MS (0x51)
#define TCS34725_INTEGRATIONTIME_480MS (0x38)
#define TCS34725_INTEGRATIONTIME_499MS (0x30)
#define TCS34725_INTEGRATIONTIME_540MS (0x1F)
#define TCS34725_INTEGRATIONTIME_600MS (0x06)
#define TCS34725_INTEGRATIONTIME_614MS (0x00)

typedef uint8_t tcs34725IntegrationTime_t;

typedef enum {
  TCS34725_GAIN_1X = 0x00,
  TCS34725_GAIN_4X = 0x01,
  TCS34725_GAIN_16X = 0x02,
  TCS34725_GAIN_60X = 0x03
} tcs34725Gain_t;

class Adafruit_TCS34725 {
public:
  Adafruit_TCS34725(uint8_t it = TCS34725_INTEGRATIONTIME_2_4MS,
                    tcs34725Gain_t gain = TCS34725_GAIN_1X)
      : _wire(&Wire), _addr(TCS34725_ADDRESS), _initialized(false),
        _integrationTime(it), _gain(gain) {}

  bool begin(uint8_t addr = TCS34725_ADDRESS, TwoWire *theWire = &Wire) {
    _addr = addr;
    _wire = theWire ? theWire : &Wire;
    _wire->begin();
    return init();
  }

  bool init() {
    uint8_t id = read8(TCS34725_ID);
    if (id != 0x44 && id != 0x4D && id != 0x10) {
      return false;
    }
    _initialized = true;
    setIntegrationTime(_integrationTime);
    setGain(_gain);
    enable();
    return true;
  }

  void setIntegrationTime(uint8_t it) {
    _integrationTime = it;
    if (_initialized) {
      write8(TCS34725_ATIME, _integrationTime);
    }
  }

  void setGain(tcs34725Gain_t gain) {
    _gain = gain;
    if (_initialized) {
      write8(TCS34725_CONTROL, (uint8_t)_gain);
    }
  }

  void enable() {
    write8(TCS34725_ENABLE, TCS34725_ENABLE_PON);
    delay(3);
    write8(TCS34725_ENABLE, TCS34725_ENABLE_PON | TCS34725_ENABLE_AEN);
    uint16_t waitMs = (uint16_t)(((256U - (uint16_t)_integrationTime) * 12U) / 5U) + 1U;
    delay(waitMs);
  }

  void disable() {
    uint8_t reg = read8(TCS34725_ENABLE);
    write8(TCS34725_ENABLE, reg & (uint8_t)~(TCS34725_ENABLE_PON | TCS34725_ENABLE_AEN));
  }

  void getRawData(uint16_t *r, uint16_t *g, uint16_t *b, uint16_t *c) {
    if (!_initialized) {
      begin();
    }
    uint16_t cv = read16(TCS34725_CDATAL);
    uint16_t rv = read16(TCS34725_RDATAL);
    uint16_t gv = read16(TCS34725_GDATAL);
    uint16_t bv = read16(TCS34725_BDATAL);
    if (c) *c = cv;
    if (r) *r = rv;
    if (g) *g = gv;
    if (b) *b = bv;
    uint16_t waitMs = (uint16_t)(((256U - (uint16_t)_integrationTime) * 12U) / 5U) + 1U;
    delay(waitMs);
  }

  void getRawDataOneShot(uint16_t *r, uint16_t *g, uint16_t *b, uint16_t *c) {
    if (!_initialized) {
      begin();
    }
    enable();
    getRawData(r, g, b, c);
    disable();
  }

  void getRGB(float *r, float *g, float *b) {
    uint16_t red = 0, green = 0, blue = 0, clear = 0;
    getRawData(&red, &green, &blue, &clear);
    if (clear == 0) {
      if (r) *r = 0.0f;
      if (g) *g = 0.0f;
      if (b) *b = 0.0f;
      return;
    }
    float sum = (float)clear;
    if (r) *r = ((float)red / sum) * 255.0f;
    if (g) *g = ((float)green / sum) * 255.0f;
    if (b) *b = ((float)blue / sum) * 255.0f;
  }

  uint16_t calculateColorTemperature(uint16_t r, uint16_t g, uint16_t b) {
    if (r == 0 && g == 0 && b == 0) {
      return 0;
    }
    float X = (-0.14282f * r) + (1.54924f * g) + (-0.95641f * b);
    float Y = (-0.32466f * r) + (1.57837f * g) + (-0.73191f * b);
    float Z = (-0.68202f * r) + (0.77073f * g) + (0.56332f * b);
    float denom = X + Y + Z;
    if (denom <= 0.0f) {
      return 0;
    }
    float xc = X / denom;
    float yc = Y / denom;
    float n = (xc - 0.3320f) / (0.1858f - yc);
    float cct = (449.0f * n * n * n) + (3525.0f * n * n) + (6823.3f * n) + 5520.33f;
    return cct > 0.0f ? (uint16_t)cct : 0;
  }

  uint16_t calculateColorTemperature_dn40(uint16_t r, uint16_t g, uint16_t b, uint16_t c) {
    if (c == 0) {
      return 0;
    }
    uint16_t ir = (r + g + b > c) ? (uint16_t)((r + g + b - c) / 2U) : 0U;
    uint16_t r2 = r > ir ? (uint16_t)(r - ir) : 0U;
    uint16_t b2 = b > ir ? (uint16_t)(b - ir) : 0U;
    if (r2 == 0) {
      return 0;
    }
    return (uint16_t)((3810UL * (uint32_t)b2) / (uint32_t)r2 + 1391UL);
  }

  uint16_t calculateLux(uint16_t r, uint16_t g, uint16_t b) {
    float illuminance = (-0.32466f * r) + (1.57837f * g) + (-0.73191f * b);
    return illuminance > 0.0f ? (uint16_t)illuminance : 0;
  }

  void write8(uint8_t reg, uint32_t value) {
    _wire->beginTransmission(_addr);
    _wire->write((uint8_t)(TCS34725_COMMAND_BIT | (reg & 0x1F)));
    _wire->write((uint8_t)(value & 0xFF));
    _wire->endTransmission();
  }

  uint8_t read8(uint8_t reg) {
    _wire->beginTransmission(_addr);
    _wire->write((uint8_t)(TCS34725_COMMAND_BIT | (reg & 0x1F)));
    if (_wire->endTransmission() != 0) {
      return 0;
    }
    if (_wire->requestFrom(_addr, (uint8_t)1) < 1) {
      return 0;
    }
    return (uint8_t)_wire->read();
  }

  uint16_t read16(uint8_t reg) {
    _wire->beginTransmission(_addr);
    _wire->write((uint8_t)(TCS34725_COMMAND_AUTO_INC | (reg & 0x1F)));
    if (_wire->endTransmission() != 0) {
      return 0;
    }
    if (_wire->requestFrom(_addr, (uint8_t)2) < 2) {
      return 0;
    }
    uint16_t lo = (uint16_t)_wire->read();
    uint16_t hi = (uint16_t)_wire->read();
    return (uint16_t)((hi << 8) | lo);
  }

  void setInterrupt(bool flag) {
    uint8_t r = read8(TCS34725_ENABLE);
    if (flag) {
      r &= (uint8_t)~TCS34725_ENABLE_AIEN;
    } else {
      r |= TCS34725_ENABLE_AIEN;
    }
    write8(TCS34725_ENABLE, r);
  }

  void clearInterrupt() {
    _wire->beginTransmission(_addr);
    _wire->write((uint8_t)(TCS34725_COMMAND_BIT | 0x66));
    _wire->endTransmission();
  }

  void setIntLimits(uint16_t low, uint16_t high) {
    write8(TCS34725_AILTL, low & 0xFF);
    write8(TCS34725_AILTH, (low >> 8) & 0xFF);
    write8(TCS34725_AIHTL, high & 0xFF);
    write8(TCS34725_AIHTH, (high >> 8) & 0xFF);
  }

private:
  TwoWire *_wire;
  uint8_t _addr;
  bool _initialized;
  uint8_t _integrationTime;
  tcs34725Gain_t _gain;
};

#endif
