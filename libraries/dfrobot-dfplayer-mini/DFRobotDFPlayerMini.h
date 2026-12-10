// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room DFPlayer Mini / YX5200-24SS 9600 bps 10-byte UART driver.
#pragma once

#include <Arduino.h>
#include <Stream.h>
#include <stdint.h>

#define DFPLAYER_EQ_NORMAL 0
#define DFPLAYER_EQ_POP 1
#define DFPLAYER_EQ_ROCK 2
#define DFPLAYER_EQ_JAZZ 3
#define DFPLAYER_EQ_CLASSIC 4
#define DFPLAYER_EQ_BASS 5

#define DFPLAYER_DEVICE_U_DISK 1
#define DFPLAYER_DEVICE_SD 2
#define DFPLAYER_DEVICE_AUX 3
#define DFPLAYER_DEVICE_SLEEP 4
#define DFPLAYER_DEVICE_FLASH 5

#define TimeOut 0
#define WrongStack 1
#define DFPlayerCardInserted 2
#define DFPlayerCardRemoved 3
#define DFPlayerCardOnline 4
#define DFPlayerPlayFinished 5
#define DFPlayerError 6
#define DFPlayerUSBInserted 7
#define DFPlayerUSBRemoved 8
#define DFPlayerUSBOnline 9
#define DFPlayerCardUSBOnline 10
#define DFPlayerFeedBack 11

#define Busy 1
#define Sleeping 2
#define SerialWrongStack 3
#define CheckSumNotMatch 4
#define FileIndexOut 5
#define FileMismatch 6
#define Advertise 7

class DFRobotDFPlayerMini {
public:
  DFRobotDFPlayerMini() = default;

  bool begin(Stream &stream, bool isACK = true, bool doReset = true) {
    _serial = &stream;
    _isACK = isACK;
    _rxIdx = 0;
    _isAvailable = false;
    _handleType = TimeOut;
    _handleParameter = 0;

    // Drain any stale bytes
    while (_serial->available()) {
      _serial->read();
    }

    if (doReset) {
      sendRaw(0x0C, 0x00, 0x00, 0x00);
    } else {
      sendRaw(0x3F, 0x00, 0x00, 0x00);
    }

    if (!isACK) {
      return true;
    }

    unsigned long start = millis();
    while ((millis() - start) < _timeOutDuration) {
      if (available()) {
        uint8_t t = readType();
        if (t == DFPlayerCardOnline || t == DFPlayerUSBOnline || t == DFPlayerCardUSBOnline) {
          return true;
        }
      }
      delay(2);
    }
    return false;
  }

  void setTimeOut(unsigned long timeOutDuration) {
    _timeOutDuration = timeOutDuration;
  }

  void next() { sendCmd(0x01, 0); }
  void previous() { sendCmd(0x02, 0); }
  void play(int fileNumber = 1) { sendCmd(0x03, (uint16_t)fileNumber); }
  void volumeUp() { sendCmd(0x04, 0); }
  void volumeDown() { sendCmd(0x05, 0); }
  void volume(uint8_t vol) { sendCmd(0x06, vol > 30 ? 30 : vol); }
  void EQ(uint8_t eq) { sendCmd(0x07, eq); }
  void loop(int fileNumber) { sendCmd(0x08, (uint16_t)fileNumber); }
  void outputDevice(uint8_t device) { sendCmd(0x09, device); }
  void sleep() { sendCmd(0x0A, 0); }
  void reset() { sendRaw(0x0C, 0x00, 0x00, 0x00); }
  void start() { sendCmd(0x0D, 0); }
  void pause() { sendCmd(0x0E, 0); }
  void playFolder(uint8_t folderNumber, uint8_t fileNumber) {
    sendCmdBytes(0x0F, folderNumber, fileNumber);
  }
  void outputSetting(bool enable, uint8_t gain) {
    sendCmdBytes(0x10, enable ? 1 : 0, gain);
  }
  void enableLoopAll() { sendCmd(0x11, 1); }
  void disableLoopAll() { sendCmd(0x11, 0); }
  void playMp3Folder(int fileNumber) { sendCmd(0x12, (uint16_t)fileNumber); }
  void advertise(int fileNumber) { sendCmd(0x13, (uint16_t)fileNumber); }
  void stopAdvertise() { sendCmd(0x15, 0); }
  void stop() { sendCmd(0x16, 0); }
  void loopFolder(int folderNumber) { sendCmd(0x17, (uint16_t)folderNumber); }
  void randomAll() { sendCmd(0x18, 0); }
  void enableLoop() { sendCmd(0x19, 0); }
  void disableLoop() { sendCmd(0x19, 1); }
  void enableDAC() { sendCmd(0x1A, 0); }
  void disableDAC() { sendCmd(0x1A, 1); }

  bool available() {
    if (!_serial) return false;
    while (_serial->available()) {
      uint8_t b = (uint8_t)_serial->read();
      if (_rxIdx == 0) {
        if (b == 0x7E) _rxBuf[_rxIdx++] = b;
      } else if (_rxIdx == 1) {
        if (b == 0xFF) _rxBuf[_rxIdx++] = b;
        else _rxIdx = (b == 0x7E) ? 1 : 0;
      } else {
        _rxBuf[_rxIdx++] = b;
        if (_rxIdx >= 10) {
          _rxIdx = 0;
          if (parseReceived()) {
            return true;
          }
        }
      }
    }
    return _isAvailable;
  }

  bool waitAvailable(unsigned long duration = 0) {
    unsigned long timeout = duration ? duration : _timeOutDuration;
    unsigned long start = millis();
    while (!available()) {
      if ((millis() - start) >= timeout) {
        _handleType = TimeOut;
        _handleParameter = 0;
        return false;
      }
      delay(1);
    }
    return true;
  }

  uint8_t readType() {
    _isAvailable = false;
    return _handleType;
  }

  uint16_t read() {
    _isAvailable = false;
    return _handleParameter;
  }

  int readState() { return query(0x42, 0, 0); }
  int readVolume() { return query(0x43, 0, 0); }
  int readEQ() { return query(0x44, 0, 0); }
  int readFileCounts(uint8_t device = DFPLAYER_DEVICE_SD) {
    uint8_t cmd = (device == DFPLAYER_DEVICE_U_DISK) ? 0x47 : (device == DFPLAYER_DEVICE_FLASH ? 0x49 : 0x48);
    return query(cmd, 0, 0);
  }
  int readCurrentFileNumber(uint8_t device = DFPLAYER_DEVICE_SD) {
    uint8_t cmd = (device == DFPLAYER_DEVICE_U_DISK) ? 0x4B : (device == DFPLAYER_DEVICE_FLASH ? 0x4D : 0x4C);
    return query(cmd, 0, 0);
  }
  int readFileCountsInFolder(int folderNumber) {
    return query(0x4E, (uint8_t)((folderNumber >> 8) & 0xFF), (uint8_t)(folderNumber & 0xFF));
  }

private:
  void sendRaw(uint8_t cmd, uint8_t fb, uint8_t p1, uint8_t p2) {
    if (!_serial) return;
    uint16_t sum = (uint16_t)(0xFFU + 0x06U + cmd + fb + p1 + p2);
    uint16_t chk = (uint16_t)(0U - sum);
    uint8_t frame[10] = {
      0x7E, 0xFF, 0x06, cmd, fb, p1, p2,
      (uint8_t)((chk >> 8) & 0xFF), (uint8_t)(chk & 0xFF), 0xEF
    };
    _serial->write(frame, 10);
    _serial->flush();
  }

  void sendCmd(uint8_t cmd, uint16_t param) {
    sendCmdBytes(cmd, (uint8_t)((param >> 8) & 0xFF), (uint8_t)(param & 0xFF));
  }

  void sendCmdBytes(uint8_t cmd, uint8_t p1, uint8_t p2) {
    sendRaw(cmd, _isACK ? 0x01 : 0x00, p1, p2);
    if (_isACK) {
      unsigned long start = millis();
      while ((millis() - start) < _timeOutDuration) {
        if (available()) {
          if (_handleType == DFPlayerFeedBack) {
            _isAvailable = false;
            return;
          }
          return;
        }
        delay(1);
      }
    }
  }

  int query(uint8_t cmd, uint8_t p1, uint8_t p2) {
    if (!_serial) return -1;
    // Drain pending packets before issuing query
    while (_serial->available()) {
      _serial->read();
    }
    _rxIdx = 0;
    _isAvailable = false;
    sendRaw(cmd, 0x00, p1, p2);
    unsigned long start = millis();
    while ((millis() - start) < _timeOutDuration) {
      if (available()) {
        if (_lastCmd == cmd) {
          _isAvailable = false;
          return (int)_handleParameter;
        }
        _isAvailable = false;
      }
      delay(1);
    }
    return -1;
  }

  bool parseReceived() {
    if (_rxBuf[0] != 0x7E || _rxBuf[1] != 0xFF || _rxBuf[2] != 0x06 || _rxBuf[9] != 0xEF) {
      _handleType = WrongStack;
      _handleParameter = 0;
      _isAvailable = true;
      return true;
    }
    uint16_t sum = (uint16_t)(_rxBuf[1] + _rxBuf[2] + _rxBuf[3] + _rxBuf[4] + _rxBuf[5] + _rxBuf[6]);
    uint16_t expected = (uint16_t)(0U - sum);
    uint16_t actual = (uint16_t)(((uint16_t)_rxBuf[7] << 8) | _rxBuf[8]);
    if (actual != expected) {
      _handleType = DFPlayerError;
      _handleParameter = CheckSumNotMatch;
      _isAvailable = true;
      return true;
    }
    _lastCmd = _rxBuf[3];
    _handleParameter = (uint16_t)(((uint16_t)_rxBuf[5] << 8) | _rxBuf[6]);
    switch (_lastCmd) {
      case 0x3A: _handleType = (_handleParameter == 1) ? DFPlayerUSBInserted : DFPlayerCardInserted; break;
      case 0x3B: _handleType = (_handleParameter == 1) ? DFPlayerUSBRemoved : DFPlayerCardRemoved; break;
      case 0x3C:
      case 0x3D:
      case 0x3E: _handleType = DFPlayerPlayFinished; break;
      case 0x3F:
        if (_handleParameter == 1) _handleType = DFPlayerUSBOnline;
        else if (_handleParameter == 2) _handleType = DFPlayerCardOnline;
        else _handleType = DFPlayerCardUSBOnline;
        break;
      case 0x40: _handleType = DFPlayerError; break;
      case 0x41: _handleType = DFPlayerFeedBack; break;
      default: _handleType = DFPlayerFeedBack; break;
    }
    _isAvailable = true;
    return true;
  }

  Stream *_serial = nullptr;
  bool _isACK = true;
  unsigned long _timeOutDuration = 500UL;
  uint8_t _rxBuf[10] = {0};
  uint8_t _rxIdx = 0;
  uint8_t _lastCmd = 0;
  uint8_t _handleType = TimeOut;
  uint16_t _handleParameter = 0;
  bool _isAvailable = false;
};
