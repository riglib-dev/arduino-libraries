// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room RFC 5905 NTPv4 client over Arduino UDP.
#pragma once

#include <Arduino.h>
#include <Udp.h>
#include <stdint.h>
#include <string.h>

#define SEVENZYYEARS 2208988800UL
#define NTP_PACKET_SIZE 48
#define NTP_DEFAULT_LOCAL_PORT 1337

class NTPClient {
public:
  explicit NTPClient(UDP &udp)
      : _udp(&udp), _poolServerName("pool.ntp.org"), _poolServerIP(0, 0, 0, 0),
        _useIp(false), _port(NTP_DEFAULT_LOCAL_PORT), _timeOffset(0),
        _updateInterval(60000UL), _currentEpoc(0), _lastUpdate(0),
        _udpSetup(false), _timeSet(false) {}

  NTPClient(UDP &udp, long timeOffset)
      : NTPClient(udp) {
    _timeOffset = timeOffset;
  }

  NTPClient(UDP &udp, const char *poolServerName, long timeOffset = 0,
            unsigned long updateInterval = 60000UL)
      : NTPClient(udp) {
    if (poolServerName) _poolServerName = poolServerName;
    _timeOffset = timeOffset;
    _updateInterval = updateInterval;
  }

  NTPClient(UDP &udp, IPAddress poolServerIP, long timeOffset = 0,
            unsigned long updateInterval = 60000UL)
      : NTPClient(udp) {
    _poolServerIP = poolServerIP;
    _useIp = true;
    _timeOffset = timeOffset;
    _updateInterval = updateInterval;
  }

  void begin(unsigned int port = NTP_DEFAULT_LOCAL_PORT) {
    _port = port;
    _udp->begin(_port);
    _udpSetup = true;
  }

  void end() {
    _udp->stop();
    _udpSetup = false;
  }

  bool update() {
    if (!_timeSet || (millis() - _lastUpdate >= _updateInterval)) {
      if (!_udpSetup) begin(_port);
      return forceUpdate();
    }
    return false;
  }

  bool forceUpdate() {
    if (!_udpSetup) begin(_port);

    while (_udp->parsePacket() > 0) {
      _udp->flush();
    }

    sendNTPPacket();

    unsigned long startMs = millis();
    int cb = 0;
    do {
      cb = _udp->parsePacket();
      if (cb >= NTP_PACKET_SIZE) break;
      delay(5);
    } while ((millis() - startMs) < 1000UL);

    if (cb < NTP_PACKET_SIZE) {
      return false;
    }

    _lastUpdate = millis();
    _udp->read(_packetBuffer, NTP_PACKET_SIZE);

    unsigned long highWord = word(_packetBuffer[40], _packetBuffer[41]);
    unsigned long lowWord = word(_packetBuffer[42], _packetBuffer[43]);
    unsigned long secsSince1900 = (highWord << 16) | lowWord;
    if (secsSince1900 < SEVENZYYEARS) {
      return false;
    }
    _currentEpoc = secsSince1900 - SEVENZYYEARS;
    _timeSet = true;
    return true;
  }

  bool isTimeSet() const { return _timeSet; }

  unsigned long getEpochTime() const {
    return (unsigned long)((long)_currentEpoc + _timeOffset + (long)((millis() - _lastUpdate) / 1000UL));
  }

  int getDay() const { return (int)(((getEpochTime() / 86400UL) + 4UL) % 7UL); }
  int getHours() const { return (int)((getEpochTime() % 86400UL) / 3600UL); }
  int getMinutes() const { return (int)((getEpochTime() % 3600UL) / 60UL); }
  int getSeconds() const { return (int)(getEpochTime() % 60UL); }

  String getFormattedTime() const {
    int h = getHours();
    int m = getMinutes();
    int s = getSeconds();
    char buf[12];
    buf[0] = (char)('0' + (h / 10));
    buf[1] = (char)('0' + (h % 10));
    buf[2] = ':';
    buf[3] = (char)('0' + (m / 10));
    buf[4] = (char)('0' + (m % 10));
    buf[5] = ':';
    buf[6] = (char)('0' + (s / 10));
    buf[7] = (char)('0' + (s % 10));
    buf[8] = '\0';
    return String(buf);
  }

  void setTimeOffset(int timeOffset) { _timeOffset = timeOffset; }
  void setUpdateInterval(unsigned long updateInterval) { _updateInterval = updateInterval; }
  void setPoolServerName(const char *poolServerName) {
    if (poolServerName) {
      _poolServerName = poolServerName;
      _useIp = false;
    }
  }

private:
  void sendNTPPacket() {
    memset(_packetBuffer, 0, NTP_PACKET_SIZE);
    _packetBuffer[0] = 0b11100011; // LI=3, Version=4, Mode=3 (Client)
    _packetBuffer[1] = 0;
    _packetBuffer[2] = 6;
    _packetBuffer[3] = 0xEC;
    _packetBuffer[12] = 49;
    _packetBuffer[13] = 0x4E;
    _packetBuffer[14] = 49;
    _packetBuffer[15] = 52;

    if (_useIp) {
      _udp->beginPacket(_poolServerIP, 123);
    } else {
      _udp->beginPacket(_poolServerName, 123);
    }
    _udp->write(_packetBuffer, NTP_PACKET_SIZE);
    _udp->endPacket();
  }

  UDP *_udp;
  const char *_poolServerName;
  IPAddress _poolServerIP;
  bool _useIp;
  unsigned int _port;
  long _timeOffset;
  unsigned long _updateInterval;
  unsigned long _currentEpoc;
  unsigned long _lastUpdate;
  bool _udpSetup;
  bool _timeSet;
  uint8_t _packetBuffer[NTP_PACKET_SIZE];
};
