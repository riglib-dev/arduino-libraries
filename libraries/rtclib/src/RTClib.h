// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room DS1307 / DS3231 real-time clock driver and DateTime/TimeSpan types.
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>

#define SECONDS_FROM_1970_TO_2000 946684800UL

class TimeSpan {
public:
  TimeSpan(int32_t seconds = 0) : _seconds(seconds) {}
  TimeSpan(int16_t days, int8_t hours, int8_t minutes, int8_t seconds)
      : _seconds((int32_t)days * 86400L + (int32_t)hours * 3600L + (int32_t)minutes * 60L +
                 seconds) {}
  TimeSpan(const TimeSpan &copy) : _seconds(copy._seconds) {}

  int16_t days() const { return (int16_t)(_seconds / 86400L); }
  int8_t hours() const { return (int8_t)((_seconds / 3600L) % 24L); }
  int8_t minutes() const { return (int8_t)((_seconds / 60L) % 60L); }
  int8_t seconds() const { return (int8_t)(_seconds % 60L); }
  int32_t totalseconds() const { return _seconds; }

  TimeSpan operator+(const TimeSpan &right) const { return TimeSpan(_seconds + right._seconds); }
  TimeSpan operator-(const TimeSpan &right) const { return TimeSpan(_seconds - right._seconds); }

protected:
  int32_t _seconds;
};

class DateTime {
public:
  enum timestampOpt {
    TIMESTAMP_FULL,
    TIMESTAMP_TIME,
    TIMESTAMP_DATE,
  };

  DateTime(uint32_t unixTime = SECONDS_FROM_1970_TO_2000);
  DateTime(uint16_t year, uint8_t month, uint8_t day, uint8_t hour = 0, uint8_t min = 0,
           uint8_t sec = 0);
  DateTime(const DateTime &copy);
  DateTime(const char *date, const char *time);
  DateTime(const __FlashStringHelper *date, const __FlashStringHelper *time);
  DateTime(const char *iso8601dateTime);

  bool isValid() const;
  uint16_t year() const { return (uint16_t)(2000U + _yOff); }
  uint8_t month() const { return _m; }
  uint8_t day() const { return _d; }
  uint8_t hour() const { return _hh; }
  uint8_t twelveHour() const {
    if (_hh == 0 || _hh == 12) return 12;
    return _hh > 12 ? (uint8_t)(_hh - 12) : _hh;
  }
  uint8_t isPM() const { return _hh >= 12 ? 1 : 0; }
  uint8_t minute() const { return _mm; }
  uint8_t second() const { return _ss; }
  uint8_t dayOfTheWeek() const;

  uint32_t secondstime() const;
  uint32_t unixtime() const { return secondstime() + SECONDS_FROM_1970_TO_2000; }
  String timestamp(timestampOpt opt = TIMESTAMP_FULL) const;

  DateTime operator+(const TimeSpan &span) const {
    return DateTime((uint32_t)((int32_t)unixtime() + span.totalseconds()));
  }
  DateTime operator-(const TimeSpan &span) const {
    return DateTime((uint32_t)((int32_t)unixtime() - span.totalseconds()));
  }
  TimeSpan operator-(const DateTime &right) const {
    return TimeSpan((int32_t)(unixtime() - right.unixtime()));
  }
  bool operator<(const DateTime &right) const { return unixtime() < right.unixtime(); }
  bool operator>(const DateTime &right) const { return right < *this; }
  bool operator<=(const DateTime &right) const { return !(right < *this); }
  bool operator>=(const DateTime &right) const { return !(*this < right); }
  bool operator==(const DateTime &right) const { return unixtime() == right.unixtime(); }
  bool operator!=(const DateTime &right) const { return !(*this == right); }

protected:
  uint8_t _yOff;
  uint8_t _m;
  uint8_t _d;
  uint8_t _hh;
  uint8_t _mm;
  uint8_t _ss;
};

enum Ds1307SqwPinMode {
  DS1307_OFF = 0x00,
  DS1307_ON = 0x80,
  DS1307_SquareWave1HZ = 0x10,
  DS1307_SquareWave4kHz = 0x11,
  DS1307_SquareWave8kHz = 0x12,
  DS1307_SquareWave32kHz = 0x13,
};

enum Ds3231SqwPinMode {
  DS3231_OFF = 0x1C,
  DS3231_SquareWave1Hz = 0x00,
  DS3231_SquareWave1kHz = 0x08,
  DS3231_SquareWave4kHz = 0x10,
  DS3231_SquareWave8kHz = 0x18,
};

class RTC_DS1307 {
public:
  bool begin(TwoWire *wireInstance = &Wire);
  void adjust(const DateTime &dt);
  uint8_t isrunning();
  DateTime now();
  Ds1307SqwPinMode readSqwPinMode();
  void writeSqwPinMode(Ds1307SqwPinMode mode);
  uint8_t readnvram(uint8_t address);
  void readnvram(uint8_t *buf, uint8_t size, uint8_t address);
  void writenvram(uint8_t address, uint8_t data);
  void writenvram(uint8_t address, uint8_t *buf, uint8_t size);

private:
  TwoWire *_wire = &Wire;
};

class RTC_DS3231 {
public:
  bool begin(TwoWire *wireInstance = &Wire);
  void adjust(const DateTime &dt);
  bool lostPower();
  DateTime now();
  Ds3231SqwPinMode readSqwPinMode();
  void writeSqwPinMode(Ds3231SqwPinMode mode);
  float getTemperature();

private:
  TwoWire *_wire = &Wire;
};

class RTC_Millis {
public:
  void begin(const DateTime &dt) { adjust(dt); }
  void adjust(const DateTime &dt);
  DateTime now() const;

private:
  uint32_t _lastUnix = SECONDS_FROM_1970_TO_2000;
  uint32_t _lastMillis = 0;
};
