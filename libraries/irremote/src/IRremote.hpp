// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <stdint.h>
#include "IRProtocol.h"
#include "IRVersion.h"

class IRrecv {
public:
  IRrecv();
  explicit IRrecv(uint8_t receivePin);

  void begin(uint8_t aReceivePin, bool aEnableLEDFeedback = false,
             uint8_t aFeedbackLEDPin = USE_DEFAULT_FEEDBACK_LED_PIN);
  void start();
  void stop();
  void end();
  bool decode();
  void resume();
  bool isIdle() const;
  bool available() const { return _frameReady; }

  void printIRResultShort(Print *aSerial) const;
  void printIRResultMinimal(Print *aSerial) const;

  void handleEdgeISR();

  IRData decodedIRData;

private:
  void resetCapture();
  void detachReceiver();

  uint8_t _pin;
  uint8_t _feedbackPin;
  bool _feedbackEnabled;
  bool _running;
  bool _usingExternalIrq;
  bool _usingPcint;

  volatile uint8_t _state;
  volatile uint32_t _lastEdgeUs;
  volatile uint8_t _lastLevel;
  volatile uint32_t _shiftBits;
  volatile uint8_t _bitIndex;
  volatile bool _frameReady;

  volatile decode_type_t _latchedProtocol;
  volatile uint16_t _latchedAddress;
  volatile uint16_t _latchedCommand;
  volatile uint32_t _latchedRaw;
  volatile uint8_t _latchedFlags;
  uint16_t _prevAddress;
  uint16_t _prevCommand;
  uint32_t _prevRaw;
};

class IRsend {
public:
  IRsend();
  explicit IRsend(uint8_t sendPin);

  void begin(uint8_t aSendPin, bool aEnableLEDFeedback = false,
             uint8_t aFeedbackLEDPin = USE_DEFAULT_FEEDBACK_LED_PIN);
  void setSendPin(uint8_t aSendPin);

  void sendNEC(uint16_t aAddress, uint8_t aCommand, int_fast8_t aNumberOfRepeats = 0);
  void sendNEC2(uint16_t aAddress, uint8_t aCommand, int_fast8_t aNumberOfRepeats = 0);
  void sendRaw(const uint16_t aBufferWithMicroseconds[], uint_fast16_t aLengthOfBuffer,
               uint_fast8_t aIRFrequencyKilohertz);

private:
  void mark(uint16_t usec, uint8_t khz = 38);
  void space(uint16_t usec);

  uint8_t _sendPin;
  uint8_t _feedbackPin;
  bool _feedbackEnabled;
};

extern IRrecv IrReceiver;
extern IRsend IrSender;
