// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room NMEA-0183 GNSS parser ($GPRMC/$GNRMC, $GPGGA/$GNGGA).
#pragma once

#include <Arduino.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct RawDegrees {
  uint16_t deg;
  uint32_t billionths;
  bool negative;
  RawDegrees() : deg(0), billionths(0), negative(false) {}
};

struct TinyGPSLocation {
  bool isValid() const { return _valid; }
  bool isUpdated() const { return _updated; }
  uint32_t age() const { return _valid ? (millis() - _lastCommitMs) : 0xFFFFFFFFUL; }
  const RawDegrees &rawLat() { _updated = false; return _rawLat; }
  const RawDegrees &rawLng() { _updated = false; return _rawLng; }
  double lat() { _updated = false; return _lat; }
  double lng() { _updated = false; return _lng; }

  void commit(double latitude, double longitude) {
    _lat = latitude;
    _lng = longitude;
    fillRaw(_rawLat, latitude);
    fillRaw(_rawLng, longitude);
    _valid = true;
    _updated = true;
    _lastCommitMs = millis();
  }

private:
  static void fillRaw(RawDegrees &r, double val) {
    r.negative = val < 0.0;
    double a = fabs(val);
    r.deg = (uint16_t)a;
    r.billionths = (uint32_t)((a - (double)r.deg) * 1e9);
  }
  bool _valid = false;
  bool _updated = false;
  uint32_t _lastCommitMs = 0;
  double _lat = 0.0;
  double _lng = 0.0;
  RawDegrees _rawLat;
  RawDegrees _rawLng;
};

struct TinyGPSDate {
  bool isValid() const { return _valid; }
  bool isUpdated() const { return _updated; }
  uint32_t age() const { return _valid ? (millis() - _lastCommitMs) : 0xFFFFFFFFUL; }
  uint32_t value() { _updated = false; return _ddmmyy; }
  uint16_t year() { _updated = false; return (uint16_t)(2000U + (_ddmmyy % 100UL)); }
  uint8_t month() { _updated = false; return (uint8_t)((_ddmmyy / 100UL) % 100UL); }
  uint8_t day() { _updated = false; return (uint8_t)(_ddmmyy / 10000UL); }

  void commit(uint32_t ddmmyy) {
    _ddmmyy = ddmmyy;
    _valid = true;
    _updated = true;
    _lastCommitMs = millis();
  }

private:
  bool _valid = false;
  bool _updated = false;
  uint32_t _lastCommitMs = 0;
  uint32_t _ddmmyy = 0;
};

struct TinyGPSTime {
  bool isValid() const { return _valid; }
  bool isUpdated() const { return _updated; }
  uint32_t age() const { return _valid ? (millis() - _lastCommitMs) : 0xFFFFFFFFUL; }
  uint32_t value() { _updated = false; return _hhmmsscc; }
  uint8_t hour() { _updated = false; return (uint8_t)(_hhmmsscc / 1000000UL); }
  uint8_t minute() { _updated = false; return (uint8_t)((_hhmmsscc / 10000UL) % 100UL); }
  uint8_t second() { _updated = false; return (uint8_t)((_hhmmsscc / 100UL) % 100UL); }
  uint8_t centisecond() { _updated = false; return (uint8_t)(_hhmmsscc % 100UL); }

  void commit(uint32_t hhmmsscc) {
    _hhmmsscc = hhmmsscc;
    _valid = true;
    _updated = true;
    _lastCommitMs = millis();
  }

private:
  bool _valid = false;
  bool _updated = false;
  uint32_t _lastCommitMs = 0;
  uint32_t _hhmmsscc = 0;
};

struct TinyGPSDecimal {
  bool isValid() const { return _valid; }
  bool isUpdated() const { return _updated; }
  uint32_t age() const { return _valid ? (millis() - _lastCommitMs) : 0xFFFFFFFFUL; }
  int32_t value() { _updated = false; return _val; }

  void commit(int32_t hundredths) {
    _val = hundredths;
    _valid = true;
    _updated = true;
    _lastCommitMs = millis();
  }

protected:
  bool _valid = false;
  bool _updated = false;
  uint32_t _lastCommitMs = 0;
  int32_t _val = 0;
};

struct TinyGPSInteger {
  bool isValid() const { return _valid; }
  bool isUpdated() const { return _updated; }
  uint32_t age() const { return _valid ? (millis() - _lastCommitMs) : 0xFFFFFFFFUL; }
  uint32_t value() { _updated = false; return _val; }

  void commit(uint32_t v) {
    _val = v;
    _valid = true;
    _updated = true;
    _lastCommitMs = millis();
  }

private:
  bool _valid = false;
  bool _updated = false;
  uint32_t _lastCommitMs = 0;
  uint32_t _val = 0;
};

struct TinyGPSSpeed : TinyGPSDecimal {
  double knots() { return value() / 100.0; }
  double mph() { return value() * 0.0115077945; }
  double mps() { return value() * 0.0051444444; }
  double kmph() { return value() * 0.01852; }
};

struct TinyGPSCourse : TinyGPSDecimal {
  double deg() { return value() / 100.0; }
};

struct TinyGPSAltitude : TinyGPSDecimal {
  double meters() { return value() / 100.0; }
  double miles() { return value() * 0.00000621371; }
  double kilometers() { return value() * 0.00001; }
  double feet() { return value() * 0.0328084; }
};

struct TinyGPSHDOP : TinyGPSDecimal {
  double hdop() { return value() / 100.0; }
};

class TinyGPSPlus {
public:
  TinyGPSLocation location;
  TinyGPSDate date;
  TinyGPSTime time;
  TinyGPSSpeed speed;
  TinyGPSCourse course;
  TinyGPSAltitude altitude;
  TinyGPSInteger satellites;
  TinyGPSHDOP hdop;

  TinyGPSPlus() = default;

  bool encode(char c) {
    ++_encodedCharCount;

    if (c == '$') {
      _inSentence = true;
      _inChecksum = false;
      _parity = 0;
      _checksumDigits = 0;
      _expectedChecksum = 0;
      _termIndex = 0;
      _termOffset = 0;
      _sentenceType = SENTENCE_OTHER;
      _hasPendingLat = false;
      _hasPendingLng = false;
      _hasPendingTime = false;
      _hasPendingDate = false;
      _hasPendingSpeed = false;
      _hasPendingCourse = false;
      _hasPendingAlt = false;
      _hasPendingSats = false;
      _hasPendingHdop = false;
      _sentenceFixValid = false;
      return false;
    }

    if (!_inSentence) return false;

    if (c == '*') {
      finishTerm();
      _inChecksum = true;
      _checksumDigits = 0;
      _expectedChecksum = 0;
      return false;
    }

    if (c == '\r' || c == '\n') {
      _inSentence = false;
      if (_inChecksum && _checksumDigits == 2) {
        if (_parity == _expectedChecksum) {
          ++_passedChecksumCount;
          return commitSentence();
        }
        ++_failedChecksumCount;
      }
      return false;
    }

    if (_inChecksum) {
      int hv = hexVal(c);
      if (hv >= 0 && _checksumDigits < 2) {
        _expectedChecksum = (uint8_t)((_expectedChecksum << 4) | (uint8_t)hv);
        ++_checksumDigits;
      }
      return false;
    }

    _parity ^= (uint8_t)c;
    if (c == ',') {
      finishTerm();
      ++_termIndex;
      _termOffset = 0;
    } else if ((size_t)_termOffset + 1U < sizeof(_term)) {
      _term[_termOffset++] = c;
    }
    return false;
  }

  TinyGPSPlus &operator<<(char c) {
    encode(c);
    return *this;
  }

  uint32_t charsProcessed() const { return _encodedCharCount; }
  uint32_t sentencesWithFix() const { return _sentencesWithFixCount; }
  uint32_t failedChecksum() const { return _failedChecksumCount; }
  uint32_t passedChecksum() const { return _passedChecksumCount; }

  static double distanceBetween(double lat1, double long1, double lat2, double long2) {
    const double dLat = radians(lat2 - lat1);
    const double dLon = radians(long2 - long1);
    const double rLat1 = radians(lat1);
    const double rLat2 = radians(lat2);
    const double s1 = sin(dLat * 0.5);
    const double s2 = sin(dLon * 0.5);
    const double a = s1 * s1 + cos(rLat1) * cos(rLat2) * s2 * s2;
    const double c = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
    return 6371000.0 * c;
  }

  static double courseTo(double lat1, double long1, double lat2, double long2) {
    const double dLon = radians(long2 - long1);
    const double rLat1 = radians(lat1);
    const double rLat2 = radians(lat2);
    const double y = sin(dLon) * cos(rLat2);
    const double x = cos(rLat1) * sin(rLat2) - sin(rLat1) * cos(rLat2) * cos(dLon);
    double deg = degrees(atan2(y, x));
    if (deg < 0.0) deg += 360.0;
    return deg;
  }

  static const char *cardinal(double courseDeg) {
    static const char *const dirs[16] = {
      "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
      "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"
    };
    int idx = (int)((courseDeg + 11.25) / 22.5);
    return dirs[idx & 15];
  }

private:
  enum SentenceType : uint8_t { SENTENCE_OTHER = 0, SENTENCE_RMC = 1, SENTENCE_GGA = 2 };

  static int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
  }

  static int32_t parseDecimal100(const char *s) {
    if (!s || !*s) return 0;
    double v = atof(s);
    return (int32_t)(v >= 0.0 ? (v * 100.0 + 0.5) : (v * 100.0 - 0.5));
  }

  static double parseNmeaCoord(const char *s) {
    double raw = atof(s);
    int deg = (int)(raw / 100.0);
    double mins = raw - (double)deg * 100.0;
    return (double)deg + (mins / 60.0);
  }

  static uint32_t parseUtcTime(const char *s) {
    double v = atof(s);
    return (uint32_t)(v * 100.0 + 0.5);
  }

  void finishTerm() {
    _term[_termOffset] = '\0';
    if (_termOffset == 0) return;

    if (_termIndex == 0) {
      if (_termOffset >= 5) {
        const char *suf = _term + (_termOffset - 3);
        if (strcmp(suf, "RMC") == 0) _sentenceType = SENTENCE_RMC;
        else if (strcmp(suf, "GGA") == 0) _sentenceType = SENTENCE_GGA;
      }
      return;
    }

    if (_sentenceType == SENTENCE_RMC) {
      switch (_termIndex) {
        case 1: _pendingTime = parseUtcTime(_term); _hasPendingTime = true; break;
        case 2: _sentenceFixValid = (_term[0] == 'A'); break;
        case 3: _pendingLat = parseNmeaCoord(_term); _hasPendingLat = true; break;
        case 4: if (_term[0] == 'S') _pendingLat = -fabs(_pendingLat); break;
        case 5: _pendingLng = parseNmeaCoord(_term); _hasPendingLng = true; break;
        case 6: if (_term[0] == 'W') _pendingLng = -fabs(_pendingLng); break;
        case 7: _pendingSpeed = parseDecimal100(_term); _hasPendingSpeed = true; break;
        case 8: _pendingCourse = parseDecimal100(_term); _hasPendingCourse = true; break;
        case 9: _pendingDate = (uint32_t)strtoul(_term, nullptr, 10); _hasPendingDate = true; break;
        default: break;
      }
    } else if (_sentenceType == SENTENCE_GGA) {
      switch (_termIndex) {
        case 1: _pendingTime = parseUtcTime(_term); _hasPendingTime = true; break;
        case 2: _pendingLat = parseNmeaCoord(_term); _hasPendingLat = true; break;
        case 3: if (_term[0] == 'S') _pendingLat = -fabs(_pendingLat); break;
        case 4: _pendingLng = parseNmeaCoord(_term); _hasPendingLng = true; break;
        case 5: if (_term[0] == 'W') _pendingLng = -fabs(_pendingLng); break;
        case 6: _sentenceFixValid = (_term[0] != '0'); break;
        case 7: _pendingSats = (uint32_t)strtoul(_term, nullptr, 10); _hasPendingSats = true; break;
        case 8: _pendingHdop = parseDecimal100(_term); _hasPendingHdop = true; break;
        case 9: _pendingAlt = parseDecimal100(_term); _hasPendingAlt = true; break;
        default: break;
      }
    }
  }

  bool commitSentence() {
    if (_sentenceType == SENTENCE_OTHER) return false;
    if (_hasPendingTime) time.commit(_pendingTime);
    if (_hasPendingDate) date.commit(_pendingDate);
    if (_hasPendingSats) satellites.commit(_pendingSats);
    if (_hasPendingHdop) hdop.commit(_pendingHdop);
    if (_sentenceFixValid) {
      ++_sentencesWithFixCount;
      if (_hasPendingLat && _hasPendingLng) location.commit(_pendingLat, _pendingLng);
      if (_hasPendingSpeed) speed.commit(_pendingSpeed);
      if (_hasPendingCourse) course.commit(_pendingCourse);
      if (_hasPendingAlt) altitude.commit(_pendingAlt);
    }
    return true;
  }

  bool _inSentence = false;
  bool _inChecksum = false;
  uint8_t _parity = 0;
  uint8_t _expectedChecksum = 0;
  uint8_t _checksumDigits = 0;
  uint8_t _termIndex = 0;
  uint8_t _termOffset = 0;
  SentenceType _sentenceType = SENTENCE_OTHER;
  char _term[24] = {0};

  bool _sentenceFixValid = false;
  bool _hasPendingLat = false;
  bool _hasPendingLng = false;
  bool _hasPendingTime = false;
  bool _hasPendingDate = false;
  bool _hasPendingSpeed = false;
  bool _hasPendingCourse = false;
  bool _hasPendingAlt = false;
  bool _hasPendingSats = false;
  bool _hasPendingHdop = false;

  double _pendingLat = 0.0;
  double _pendingLng = 0.0;
  uint32_t _pendingTime = 0;
  uint32_t _pendingDate = 0;
  int32_t _pendingSpeed = 0;
  int32_t _pendingCourse = 0;
  int32_t _pendingAlt = 0;
  uint32_t _pendingSats = 0;
  int32_t _pendingHdop = 0;

  uint32_t _encodedCharCount = 0;
  uint32_t _sentencesWithFixCount = 0;
  uint32_t _failedChecksumCount = 0;
  uint32_t _passedChecksumCount = 0;
};
