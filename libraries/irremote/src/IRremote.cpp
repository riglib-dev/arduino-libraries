// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "IRremote.hpp"

#if defined(ESP32) || defined(ARDUINO_ARCH_ESP32)
#define RIGLIB_IR_ISR IRAM_ATTR
#else
#define RIGLIB_IR_ISR
#endif

namespace {

enum NecState : uint8_t {
  ST_IDLE = 0,
  ST_HEADER_MARK = 1,
  ST_HEADER_SPACE = 2,
  ST_BIT_MARK = 3,
  ST_BIT_SPACE = 4,
  ST_REPEAT_STOP = 5
};

// NEC pulse duration thresholds (us), generous enough to absorb TSOP38238 10-cycle
// carrier qualification/release envelope stretch (~260 us).
constexpr uint32_t HDR_MARK_MIN = 6500UL;
constexpr uint32_t HDR_MARK_MAX = 11500UL;
constexpr uint32_t HDR_SPACE_MIN = 3200UL;
constexpr uint32_t HDR_SPACE_MAX = 6000UL;
constexpr uint32_t RPT_SPACE_MIN = 1500UL;
constexpr uint32_t RPT_SPACE_MAX = 3100UL;
constexpr uint32_t BIT_MARK_MIN = 180UL;
constexpr uint32_t BIT_MARK_MAX = 1100UL;
constexpr uint32_t ZERO_SPACE_MIN = 180UL;
constexpr uint32_t ZERO_SPACE_MAX = 1050UL;
constexpr uint32_t ONE_SPACE_MIN = 1100UL;
constexpr uint32_t ONE_SPACE_MAX = 2400UL;

static IRrecv *g_activeReceiver = nullptr;

static void RIGLIB_IR_ISR irExternalIsr() {
  if (g_activeReceiver) g_activeReceiver->handleEdgeISR();
}

} // namespace

#if defined(__AVR__)
#include <avr/interrupt.h>
#if defined(PCINT0_vect)
ISR(PCINT0_vect) {
  if (g_activeReceiver) g_activeReceiver->handleEdgeISR();
}
#endif
#if defined(PCINT1_vect)
ISR(PCINT1_vect) {
  if (g_activeReceiver) g_activeReceiver->handleEdgeISR();
}
#endif
#if defined(PCINT2_vect)
ISR(PCINT2_vect) {
  if (g_activeReceiver) g_activeReceiver->handleEdgeISR();
}
#endif
#endif

const __FlashStringHelper *getProtocolString(decode_type_t protocol) {
  switch (protocol) {
    case NEC: return F("NEC");
    case NEC2: return F("NEC2");
    case ONKYO: return F("ONKYO");
    case APPLE: return F("APPLE");
    case SONY: return F("SONY");
    case SAMSUNG: return F("SAMSUNG");
    case LG: return F("LG");
    case RC5: return F("RC5");
    case RC6: return F("RC6");
    case JVC: return F("JVC");
    default: return F("UNKNOWN");
  }
}

IRrecv::IRrecv() : IRrecv(2) {}

IRrecv::IRrecv(uint8_t receivePin)
    : decodedIRData{UNKNOWN, 0, 0, 0, 0, 0, IRDATA_FLAGS_EMPTY},
      _pin(receivePin),
      _feedbackPin(0),
      _feedbackEnabled(false),
      _running(false),
      _usingExternalIrq(false),
      _usingPcint(false),
      _state(ST_IDLE),
      _lastEdgeUs(0),
      _lastLevel(HIGH),
      _shiftBits(0),
      _bitIndex(0),
      _frameReady(false),
      _latchedProtocol(UNKNOWN),
      _latchedAddress(0),
      _latchedCommand(0),
      _latchedRaw(0),
      _latchedFlags(IRDATA_FLAGS_EMPTY),
      _prevAddress(0),
      _prevCommand(0),
      _prevRaw(0) {}

void IRrecv::resetCapture() {
  _state = ST_IDLE;
  _shiftBits = 0;
  _bitIndex = 0;
  _lastEdgeUs = micros();
  _lastLevel = (uint8_t)digitalRead(_pin);
}

void IRrecv::detachReceiver() {
  if (!_running) return;
  if (_usingExternalIrq) {
    int irq = digitalPinToInterrupt(_pin);
    if (irq != NOT_AN_INTERRUPT) detachInterrupt(irq);
    _usingExternalIrq = false;
  }
#if defined(__AVR__)
  if (_usingPcint) {
    volatile uint8_t *pcmsk = digitalPinToPCMSK(_pin);
    if (pcmsk) *pcmsk &= (uint8_t)(~_BV(digitalPinToPCMSKbit(_pin)));
    _usingPcint = false;
  }
#endif
  _running = false;
}

void IRrecv::begin(uint8_t aReceivePin, bool aEnableLEDFeedback, uint8_t aFeedbackLEDPin) {
  detachReceiver();
  _pin = aReceivePin;
  _feedbackEnabled = aEnableLEDFeedback;
  if (aEnableLEDFeedback) {
#if defined(LED_BUILTIN)
    _feedbackPin = (aFeedbackLEDPin == USE_DEFAULT_FEEDBACK_LED_PIN) ? LED_BUILTIN : aFeedbackLEDPin;
#else
    _feedbackPin = aFeedbackLEDPin;
#endif
    if (_feedbackPin != 0) pinMode(_feedbackPin, OUTPUT);
  }
  pinMode(_pin, INPUT_PULLUP);
  _frameReady = false;
  decodedIRData = {UNKNOWN, 0, 0, 0, 0, 0, IRDATA_FLAGS_EMPTY};
  start();
}

void IRrecv::start() {
  if (_running) return;
  g_activeReceiver = this;
  resetCapture();

  int irq = digitalPinToInterrupt(_pin);
  if (irq != NOT_AN_INTERRUPT) {
    attachInterrupt(irq, irExternalIsr, CHANGE);
    _usingExternalIrq = true;
    _running = true;
    return;
  }

#if defined(__AVR__)
  volatile uint8_t *pcicr = digitalPinToPCICR(_pin);
  volatile uint8_t *pcmsk = digitalPinToPCMSK(_pin);
  if (pcicr && pcmsk) {
    *pcicr |= _BV(digitalPinToPCICRbit(_pin));
    *pcmsk |= _BV(digitalPinToPCMSKbit(_pin));
    _usingPcint = true;
  }
#endif
  _running = true;
}

void IRrecv::stop() {
  detachReceiver();
}

void IRrecv::end() {
  detachReceiver();
  if (g_activeReceiver == this) g_activeReceiver = nullptr;
}

void RIGLIB_IR_ISR IRrecv::handleEdgeISR() {
  uint8_t level = (uint8_t)digitalRead(_pin);
  if (level == _lastLevel) return;

  uint32_t now = micros();
  uint32_t dur = (uint32_t)(now - _lastEdgeUs);
  _lastEdgeUs = now;
  uint8_t prevLevel = _lastLevel;
  _lastLevel = level;

  if (_frameReady) return; // Hold latched frame until user calls resume()

  // TSOP38238 active-low envelope:
  //   prevLevel == LOW  -> just finished a MARK (38 kHz burst) of duration `dur`
  //   prevLevel == HIGH -> just finished a SPACE (idle gap) of duration `dur`
  if (prevLevel == HIGH) {
    // Falling edge: start of a MARK (preceding period was SPACE)
    switch (_state) {
      case ST_IDLE:
        _state = ST_HEADER_MARK;
        break;
      case ST_HEADER_SPACE:
        if (dur >= HDR_SPACE_MIN && dur <= HDR_SPACE_MAX) {
          _shiftBits = 0;
          _bitIndex = 0;
          _state = ST_BIT_MARK;
        } else if (dur >= RPT_SPACE_MIN && dur <= RPT_SPACE_MAX) {
          _state = ST_REPEAT_STOP;
        } else {
          _state = ST_HEADER_MARK;
        }
        break;
      case ST_BIT_SPACE:
        if (dur >= ZERO_SPACE_MIN && dur <= ZERO_SPACE_MAX) {
          _bitIndex++;
          _state = ST_BIT_MARK;
        } else if (dur >= ONE_SPACE_MIN && dur <= ONE_SPACE_MAX) {
          _shiftBits |= (1UL << _bitIndex);
          _bitIndex++;
          _state = ST_BIT_MARK;
        } else {
          _state = ST_HEADER_MARK;
        }
        break;
      default:
        _state = ST_HEADER_MARK;
        break;
    }
  } else {
    // Rising edge: end of a MARK (preceding period was MARK)
    switch (_state) {
      case ST_HEADER_MARK:
        if (dur >= HDR_MARK_MIN && dur <= HDR_MARK_MAX) {
          _state = ST_HEADER_SPACE;
        } else {
          _state = ST_IDLE;
        }
        break;
      case ST_REPEAT_STOP:
        if (dur >= BIT_MARK_MIN && dur <= BIT_MARK_MAX && _prevRaw != 0) {
          _latchedProtocol = NEC;
          _latchedAddress = _prevAddress;
          _latchedCommand = _prevCommand;
          _latchedRaw = _prevRaw;
          _latchedFlags = IRDATA_FLAGS_IS_REPEAT;
          _frameReady = true;
        }
        _state = ST_IDLE;
        break;
      case ST_BIT_MARK:
        if (dur < BIT_MARK_MIN || dur > BIT_MARK_MAX) {
          // Could be a fresh 9 ms header mark
          _state = (dur >= HDR_MARK_MIN && dur <= HDR_MARK_MAX) ? ST_HEADER_SPACE : ST_IDLE;
        } else if (_bitIndex >= 32) {
          // Stop mark completed -> decode 32-bit NEC frame (LSB first)
          uint32_t raw = _shiftBits;
          uint8_t addr = (uint8_t)(raw & 0xFFUL);
          uint8_t addrInv = (uint8_t)((raw >> 8) & 0xFFUL);
          uint8_t cmd = (uint8_t)((raw >> 16) & 0xFFUL);
          uint8_t cmdInv = (uint8_t)((raw >> 24) & 0xFFUL);

          if ((uint8_t)(cmd ^ cmdInv) == 0xFFU) {
            uint16_t address = ((uint8_t)(addr ^ addrInv) == 0xFFU)
                                   ? (uint16_t)addr
                                   : (uint16_t)(((uint16_t)addrInv << 8) | addr);
            _latchedProtocol = NEC;
            _latchedAddress = address;
            _latchedCommand = cmd;
            _latchedRaw = raw;
            _latchedFlags = IRDATA_FLAGS_EMPTY;
            _prevAddress = address;
            _prevCommand = cmd;
            _prevRaw = raw;
            _frameReady = true;
          }
          _state = ST_IDLE;
        } else {
          _state = ST_BIT_SPACE;
        }
        break;
      default:
        _state = ST_IDLE;
        break;
    }
  }
}

bool IRrecv::decode() {
  if (!_running) return false;
  if (!_usingExternalIrq && !_usingPcint) {
    handleEdgeISR();
  }
  if (!_frameReady) return false;

  noInterrupts();
  decodedIRData.protocol = _latchedProtocol;
  decodedIRData.address = _latchedAddress;
  decodedIRData.command = _latchedCommand;
  decodedIRData.extra = 0;
  decodedIRData.decodedRawData = _latchedRaw;
  decodedIRData.numberOfBits = (_latchedFlags & IRDATA_FLAGS_IS_REPEAT) ? 0 : 32;
  decodedIRData.flags = _latchedFlags;
  interrupts();

  if (_feedbackEnabled && _feedbackPin != 0) {
    digitalWrite(_feedbackPin, HIGH);
  }
  return true;
}

void IRrecv::resume() {
  noInterrupts();
  _frameReady = false;
  _state = ST_IDLE;
  interrupts();
  if (_feedbackEnabled && _feedbackPin != 0) {
    digitalWrite(_feedbackPin, LOW);
  }
}

bool IRrecv::isIdle() const {
  return _state == ST_IDLE;
}

void IRrecv::printIRResultShort(Print *aSerial) const {
  if (!aSerial) return;
  aSerial->print(F("Protocol="));
  aSerial->print(getProtocolString(decodedIRData.protocol));
  aSerial->print(F(" Address=0x"));
  aSerial->print(decodedIRData.address, HEX);
  aSerial->print(F(" Command=0x"));
  aSerial->print(decodedIRData.command, HEX);
  if (decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) {
    aSerial->print(F(" Repeat"));
  }
  aSerial->println();
}

void IRrecv::printIRResultMinimal(Print *aSerial) const {
  if (!aSerial) return;
  aSerial->print(F("P="));
  aSerial->print((int)decodedIRData.protocol);
  aSerial->print(F(" A=0x"));
  aSerial->print(decodedIRData.address, HEX);
  aSerial->print(F(" C=0x"));
  aSerial->print(decodedIRData.command, HEX);
  aSerial->println();
}

IRsend::IRsend() : IRsend(3) {}

IRsend::IRsend(uint8_t sendPin)
    : _sendPin(sendPin), _feedbackPin(0), _feedbackEnabled(false) {}

void IRsend::begin(uint8_t aSendPin, bool aEnableLEDFeedback, uint8_t aFeedbackLEDPin) {
  _sendPin = aSendPin;
  _feedbackEnabled = aEnableLEDFeedback;
  _feedbackPin = aFeedbackLEDPin;
  pinMode(_sendPin, OUTPUT);
  digitalWrite(_sendPin, LOW);
}

void IRsend::setSendPin(uint8_t aSendPin) {
  _sendPin = aSendPin;
  pinMode(_sendPin, OUTPUT);
  digitalWrite(_sendPin, LOW);
}

void IRsend::mark(uint16_t usec, uint8_t khz) {
  if (khz == 0) khz = 38;
  uint16_t halfPeriod = (uint16_t)(500U / khz);
  if (halfPeriod < 4) halfPeriod = 4;
  uint32_t start = micros();
  while ((uint32_t)(micros() - start) < usec) {
    digitalWrite(_sendPin, HIGH);
    delayMicroseconds(halfPeriod);
    digitalWrite(_sendPin, LOW);
    delayMicroseconds(halfPeriod);
  }
}

void IRsend::space(uint16_t usec) {
  digitalWrite(_sendPin, LOW);
  if (usec > 0) delayMicroseconds(usec);
}

void IRsend::sendNEC(uint16_t aAddress, uint8_t aCommand, int_fast8_t aNumberOfRepeats) {
  uint8_t addrL = (uint8_t)(aAddress & 0xFFU);
  uint8_t addrH = (aAddress > 0xFFU) ? (uint8_t)(aAddress >> 8) : (uint8_t)(~addrL);
  uint32_t frame = ((uint32_t)addrL) | ((uint32_t)addrH << 8) | ((uint32_t)aCommand << 16) |
                   ((uint32_t)((uint8_t)(~aCommand)) << 24);

  mark(9000);
  space(4500);
  for (uint8_t i = 0; i < 32; i++) {
    mark(562);
    space((frame & (1UL << i)) ? 1687 : 562);
  }
  mark(562);
  space(0);

  for (int_fast8_t r = 0; r < aNumberOfRepeats; r++) {
    delay(40);
    mark(9000);
    space(2250);
    mark(562);
    space(0);
  }
}

void IRsend::sendNEC2(uint16_t aAddress, uint8_t aCommand, int_fast8_t aNumberOfRepeats) {
  for (int_fast8_t r = 0; r <= aNumberOfRepeats; r++) {
    if (r > 0) delay(40);
    sendNEC(aAddress, aCommand, 0);
  }
}

void IRsend::sendRaw(const uint16_t aBufferWithMicroseconds[], uint_fast16_t aLengthOfBuffer,
                     uint_fast8_t aIRFrequencyKilohertz) {
  for (uint_fast16_t i = 0; i < aLengthOfBuffer; i++) {
    if ((i & 1U) == 0) mark(aBufferWithMicroseconds[i], aIRFrequencyKilohertz);
    else space(aBufferWithMicroseconds[i]);
  }
}

IRrecv IrReceiver;
IRsend IrSender;
