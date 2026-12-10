// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "RTClib.h"
#include <stdio.h>
#include <string.h>

namespace {
constexpr uint8_t RTC_I2C_ADDR = 0x68;
constexpr uint8_t DAYS_IN_MONTH[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

bool isLeapYear(uint16_t y) {
  return (y % 4U == 0) && ((y % 100U != 0) || (y % 400U == 0));
}

uint16_t daysSince2000(uint16_t y, uint8_t m, uint8_t d) {
  if (y >= 2000) y -= 2000;
  uint16_t days = d;
  for (uint8_t i = 1; i < m; i++) {
    days += DAYS_IN_MONTH[i - 1];
  }
  if (m > 2 && isLeapYear((uint16_t)(2000U + y))) days++;
  return (uint16_t)(days + 365U * y + (y + 3U) / 4U - 1U);
}

uint8_t parse2Digits(const char *p) {
  uint8_t hi = (p[0] >= '0' && p[0] <= '9') ? (uint8_t)(p[0] - '0') : 0;
  uint8_t lo = (p[1] >= '0' && p[1] <= '9') ? (uint8_t)(p[1] - '0') : 0;
  return (uint8_t)(hi * 10U + lo);
}

uint8_t parseMonthName(const char *p) {
  switch (p[0]) {
    case 'J': return (p[1] == 'a') ? 1 : ((p[2] == 'n') ? 6 : 7);
    case 'F': return 2;
    case 'A': return (p[1] == 'p') ? 4 : 8;
    case 'M': return (p[2] == 'r') ? 3 : 5;
    case 'S': return 9;
    case 'O': return 10;
    case 'N': return 11;
    case 'D': return 12;
    default: return 1;
  }
}

uint8_t bcd2bin(uint8_t v) {
  return (uint8_t)((v & 0x0F) + ((v >> 4) * 10U));
}

uint8_t bin2bcd(uint8_t v) {
  return (uint8_t)(((v / 10U) << 4) | (v % 10U));
}

uint8_t readReg(TwoWire *wire, uint8_t reg) {
  wire->beginTransmission(RTC_I2C_ADDR);
  wire->write(reg);
  wire->endTransmission();
  if (wire->requestFrom((int)RTC_I2C_ADDR, 1) < 1) return 0;
  return (uint8_t)wire->read();
}

void writeReg(TwoWire *wire, uint8_t reg, uint8_t val) {
  wire->beginTransmission(RTC_I2C_ADDR);
  wire->write(reg);
  wire->write(val);
  wire->endTransmission();
}
} // namespace

// ---------------- DateTime ----------------

DateTime::DateTime(uint32_t unixTime) {
  uint32_t t = unixTime >= SECONDS_FROM_1970_TO_2000 ? (unixTime - SECONDS_FROM_1970_TO_2000) : 0;
  _ss = (uint8_t)(t % 60UL);
  t /= 60UL;
  _mm = (uint8_t)(t % 60UL);
  t /= 60UL;
  _hh = (uint8_t)(t % 24UL);
  uint16_t days = (uint16_t)(t / 24UL);

  uint8_t y = 0;
  while (true) {
    uint16_t diy = isLeapYear((uint16_t)(2000U + y)) ? 366U : 365U;
    if (days < diy) break;
    days -= diy;
    y++;
  }
  _yOff = y;

  uint8_t m = 1;
  while (m <= 12) {
    uint8_t dim = DAYS_IN_MONTH[m - 1];
    if (m == 2 && isLeapYear((uint16_t)(2000U + _yOff))) dim = 29;
    if (days < dim) break;
    days -= dim;
    m++;
  }
  _m = m;
  _d = (uint8_t)(days + 1U);
}

DateTime::DateTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t min,
                   uint8_t sec)
    : _yOff((uint8_t)(year >= 2000U ? (year - 2000U) : year)),
      _m(month),
      _d(day),
      _hh(hour),
      _mm(min),
      _ss(sec) {}

DateTime::DateTime(const DateTime &copy)
    : _yOff(copy._yOff), _m(copy._m), _d(copy._d), _hh(copy._hh), _mm(copy._mm), _ss(copy._ss) {}

DateTime::DateTime(const char *date, const char *time) {
  // Format: "Nov 28 2026" and "13:45:00"
  _yOff = parse2Digits(date + 9);
  _m = parseMonthName(date);
  _d = parse2Digits(date + 4);
  _hh = parse2Digits(time);
  _mm = parse2Digits(time + 3);
  _ss = parse2Digits(time + 6);
}

DateTime::DateTime(const __FlashStringHelper *date, const __FlashStringHelper *time) {
  char dateBuf[16];
  char timeBuf[16];
  strncpy_P(dateBuf, reinterpret_cast<const char *>(date), sizeof(dateBuf) - 1);
  dateBuf[sizeof(dateBuf) - 1] = '\0';
  strncpy_P(timeBuf, reinterpret_cast<const char *>(time), sizeof(timeBuf) - 1);
  timeBuf[sizeof(timeBuf) - 1] = '\0';
  _yOff = parse2Digits(dateBuf + 9);
  _m = parseMonthName(dateBuf);
  _d = parse2Digits(dateBuf + 4);
  _hh = parse2Digits(timeBuf);
  _mm = parse2Digits(timeBuf + 3);
  _ss = parse2Digits(timeBuf + 6);
}

DateTime::DateTime(const char *iso) {
  // Format: "2026-11-28T13:45:00"
  _yOff = parse2Digits(iso + 2);
  _m = parse2Digits(iso + 5);
  _d = parse2Digits(iso + 8);
  _hh = parse2Digits(iso + 11);
  _mm = parse2Digits(iso + 14);
  _ss = parse2Digits(iso + 17);
}

bool DateTime::isValid() const {
  if (_yOff >= 100 || _m < 1 || _m > 12 || _d < 1 || _hh > 23 || _mm > 59 || _ss > 59) return false;
  uint8_t dim = DAYS_IN_MONTH[_m - 1];
  if (_m == 2 && isLeapYear((uint16_t)(2000U + _yOff))) dim = 29;
  return _d <= dim;
}

uint8_t DateTime::dayOfTheWeek() const {
  // 2000-01-01 was Saturday (6)
  return (uint8_t)((daysSince2000(_yOff, _m, _d) + 6U) % 7U);
}

uint32_t DateTime::secondstime() const {
  uint32_t days = daysSince2000(_yOff, _m, _d);
  return ((days * 24UL + _hh) * 60UL + _mm) * 60UL + _ss;
}

String DateTime::timestamp(timestampOpt opt) const {
  char buf[24];
  if (opt == TIMESTAMP_TIME) {
    snprintf(buf, sizeof(buf), "%02u:%02u:%02u", _hh, _mm, _ss);
  } else if (opt == TIMESTAMP_DATE) {
    snprintf(buf, sizeof(buf), "%04u-%02u-%02u", (unsigned)(2000U + _yOff), _m, _d);
  } else {
    snprintf(buf, sizeof(buf), "%04u-%02u-%02uT%02u:%02u:%02u", (unsigned)(2000U + _yOff), _m, _d,
             _hh, _mm, _ss);
  }
  return String(buf);
}

// ---------------- RTC_DS1307 ----------------

bool RTC_DS1307::begin(TwoWire *wireInstance) {
  _wire = wireInstance ? wireInstance : &Wire;
  _wire->begin();
  _wire->beginTransmission(RTC_I2C_ADDR);
  return _wire->endTransmission() == 0;
}

uint8_t RTC_DS1307::isrunning() {
  uint8_t ss = readReg(_wire, 0x00);
  return (ss & 0x80) == 0 ? 1 : 0;
}

void RTC_DS1307::adjust(const DateTime &dt) {
  _wire->beginTransmission(RTC_I2C_ADDR);
  _wire->write((uint8_t)0x00);
  _wire->write((uint8_t)(bin2bcd(dt.second()) & 0x7F)); // CH = 0 starts oscillator
  _wire->write(bin2bcd(dt.minute()));
  _wire->write(bin2bcd(dt.hour()));
  _wire->write((uint8_t)(dt.dayOfTheWeek() + 1U));
  _wire->write(bin2bcd(dt.day()));
  _wire->write(bin2bcd(dt.month()));
  _wire->write(bin2bcd((uint8_t)(dt.year() >= 2000U ? dt.year() - 2000U : dt.year())));
  _wire->endTransmission();
}

DateTime RTC_DS1307::now() {
  _wire->beginTransmission(RTC_I2C_ADDR);
  _wire->write((uint8_t)0x00);
  _wire->endTransmission();

  if (_wire->requestFrom((int)RTC_I2C_ADDR, 7) < 7) {
    return DateTime(2000, 1, 1, 0, 0, 0);
  }
  uint8_t ss = bcd2bin((uint8_t)(_wire->read() & 0x7F));
  uint8_t mm = bcd2bin((uint8_t)_wire->read());
  uint8_t hhRaw = (uint8_t)_wire->read();
  uint8_t hh = (hhRaw & 0x40)
                   ? (uint8_t)((bcd2bin((uint8_t)(hhRaw & 0x1F)) % 12U) + ((hhRaw & 0x20) ? 12U : 0U))
                   : bcd2bin((uint8_t)(hhRaw & 0x3F));
  (void)_wire->read(); // day of week
  uint8_t d = bcd2bin((uint8_t)_wire->read());
  uint8_t m = bcd2bin((uint8_t)_wire->read());
  uint16_t y = (uint16_t)(bcd2bin((uint8_t)_wire->read()) + 2000U);
  return DateTime(y, m, d, hh, mm, ss);
}

Ds1307SqwPinMode RTC_DS1307::readSqwPinMode() {
  uint8_t mode = readReg(_wire, 0x07) & 0x93;
  return static_cast<Ds1307SqwPinMode>(mode);
}

void RTC_DS1307::writeSqwPinMode(Ds1307SqwPinMode mode) {
  writeReg(_wire, 0x07, (uint8_t)mode);
}

uint8_t RTC_DS1307::readnvram(uint8_t address) {
  uint8_t data = 0;
  readnvram(&data, 1, address);
  return data;
}

void RTC_DS1307::readnvram(uint8_t *buf, uint8_t size, uint8_t address) {
  if (!buf || size == 0) return;
  uint8_t addr = (uint8_t)(0x08 + (address % 56U));
  _wire->beginTransmission(RTC_I2C_ADDR);
  _wire->write(addr);
  _wire->endTransmission();
  uint8_t got = (uint8_t)_wire->requestFrom((int)RTC_I2C_ADDR, (int)size);
  for (uint8_t i = 0; i < got; i++) buf[i] = (uint8_t)_wire->read();
}

void RTC_DS1307::writenvram(uint8_t address, uint8_t data) {
  writenvram(address, &data, 1);
}

void RTC_DS1307::writenvram(uint8_t address, uint8_t *buf, uint8_t size) {
  if (!buf || size == 0) return;
  uint8_t addr = (uint8_t)(0x08 + (address % 56U));
  _wire->beginTransmission(RTC_I2C_ADDR);
  _wire->write(addr);
  for (uint8_t i = 0; i < size; i++) _wire->write(buf[i]);
  _wire->endTransmission();
}

// ---------------- RTC_DS3231 ----------------

bool RTC_DS3231::begin(TwoWire *wireInstance) {
  _wire = wireInstance ? wireInstance : &Wire;
  _wire->begin();
  _wire->beginTransmission(RTC_I2C_ADDR);
  return _wire->endTransmission() == 0;
}

bool RTC_DS3231::lostPower() {
  return (readReg(_wire, 0x0F) & 0x80) != 0;
}

void RTC_DS3231::adjust(const DateTime &dt) {
  _wire->beginTransmission(RTC_I2C_ADDR);
  _wire->write((uint8_t)0x00);
  _wire->write(bin2bcd(dt.second()));
  _wire->write(bin2bcd(dt.minute()));
  _wire->write(bin2bcd(dt.hour()));
  _wire->write((uint8_t)(dt.dayOfTheWeek() + 1U));
  _wire->write(bin2bcd(dt.day()));
  _wire->write(bin2bcd(dt.month()));
  _wire->write(bin2bcd((uint8_t)(dt.year() >= 2000U ? dt.year() - 2000U : dt.year())));
  _wire->endTransmission();

  uint8_t stat = readReg(_wire, 0x0F);
  writeReg(_wire, 0x0F, (uint8_t)(stat & ~0x80));
}

DateTime RTC_DS3231::now() {
  _wire->beginTransmission(RTC_I2C_ADDR);
  _wire->write((uint8_t)0x00);
  _wire->endTransmission();

  if (_wire->requestFrom((int)RTC_I2C_ADDR, 7) < 7) {
    return DateTime(2000, 1, 1, 0, 0, 0);
  }
  uint8_t ss = bcd2bin((uint8_t)(_wire->read() & 0x7F));
  uint8_t mm = bcd2bin((uint8_t)_wire->read());
  uint8_t hh = bcd2bin((uint8_t)(_wire->read() & 0x3F));
  (void)_wire->read();
  uint8_t d = bcd2bin((uint8_t)_wire->read());
  uint8_t m = bcd2bin((uint8_t)(_wire->read() & 0x1F));
  uint16_t y = (uint16_t)(bcd2bin((uint8_t)_wire->read()) + 2000U);
  return DateTime(y, m, d, hh, mm, ss);
}

Ds3231SqwPinMode RTC_DS3231::readSqwPinMode() {
  uint8_t mode = readReg(_wire, 0x0E) & 0x1C;
  return static_cast<Ds3231SqwPinMode>(mode);
}

void RTC_DS3231::writeSqwPinMode(Ds3231SqwPinMode mode) {
  uint8_t ctrl = (uint8_t)((readReg(_wire, 0x0E) & ~0x1C) | ((uint8_t)mode & 0x1C));
  writeReg(_wire, 0x0E, ctrl);
}

float RTC_DS3231::getTemperature() {
  _wire->beginTransmission(RTC_I2C_ADDR);
  _wire->write((uint8_t)0x11);
  _wire->endTransmission();
  if (_wire->requestFrom((int)RTC_I2C_ADDR, 2) < 2) return 25.0f;
  int8_t msb = (int8_t)_wire->read();
  uint8_t lsb = (uint8_t)_wire->read();
  return (float)msb + (float)(lsb >> 6) * 0.25f;
}

// ---------------- RTC_Millis ----------------

void RTC_Millis::adjust(const DateTime &dt) {
  _lastUnix = dt.unixtime();
  _lastMillis = millis();
}

DateTime RTC_Millis::now() const {
  uint32_t elapsedSec = (millis() - _lastMillis) / 1000UL;
  return DateTime(_lastUnix + elapsedSec);
}
