// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_SPIDevice.h"

Adafruit_SPIDevice::Adafruit_SPIDevice(int16_t cspin, uint32_t freq,
                                       BusIOBitOrder dataOrder, uint8_t dataMode,
                                       SPIClass *theSPI)
    : _spi(theSPI ? theSPI : &SPI),
      _spiSetting(freq, dataOrder, dataMode),
      _freq(freq),
      _dataOrder(dataOrder),
      _dataMode(dataMode),
      _cs(cspin),
      _sck(-1),
      _mosi(-1),
      _miso(-1),
      _begun(false) {}

Adafruit_SPIDevice::Adafruit_SPIDevice(int16_t cspin, int16_t sckpin, int16_t misopin,
                                       int16_t mosipin, uint32_t freq,
                                       BusIOBitOrder dataOrder, uint8_t dataMode)
    : _spi(nullptr),
      _spiSetting(freq, dataOrder, dataMode),
      _freq(freq),
      _dataOrder(dataOrder),
      _dataMode(dataMode),
      _cs(cspin),
      _sck(sckpin),
      _mosi(mosipin),
      _miso(misopin),
      _begun(false) {}

Adafruit_SPIDevice::~Adafruit_SPIDevice() {}

bool Adafruit_SPIDevice::begin() {
  if (_cs >= 0) {
    pinMode(_cs, OUTPUT);
    digitalWrite(_cs, HIGH);
  }
  if (_spi) {
    _spi->begin();
  } else {
    if (_sck >= 0) {
      pinMode(_sck, OUTPUT);
      uint8_t idle = (_dataMode == SPI_MODE2 || _dataMode == SPI_MODE3) ? HIGH : LOW;
      digitalWrite(_sck, idle);
    }
    if (_mosi >= 0) {
      pinMode(_mosi, OUTPUT);
      digitalWrite(_mosi, LOW);
    }
    if (_miso >= 0) {
      pinMode(_miso, INPUT);
    }
  }
  _begun = true;
  return true;
}

void Adafruit_SPIDevice::beginTransaction() {
  if (_spi) {
    _spi->beginTransaction(_spiSetting);
  }
}

void Adafruit_SPIDevice::endTransaction() {
  if (_spi) {
    _spi->endTransaction();
  }
}

void Adafruit_SPIDevice::beginTransactionWithAssertingCS() {
  beginTransaction();
  if (_cs >= 0) digitalWrite(_cs, LOW);
}

void Adafruit_SPIDevice::endTransactionWithDeassertingCS() {
  if (_cs >= 0) digitalWrite(_cs, HIGH);
  endTransaction();
}

uint8_t Adafruit_SPIDevice::softTransfer(uint8_t outByte) {
  const bool cpol = (_dataMode == SPI_MODE2 || _dataMode == SPI_MODE3);
  const bool cpha = (_dataMode == SPI_MODE1 || _dataMode == SPI_MODE3);
  const uint8_t idleLvl = cpol ? HIGH : LOW;
  const uint8_t activeLvl = cpol ? LOW : HIGH;
  const bool msb = (_dataOrder == SPI_BITORDER_MSBFIRST);
  uint8_t rx = 0;

  for (uint8_t i = 0; i < 8; i++) {
    uint8_t bitPos = msb ? (uint8_t)(7 - i) : i;
    uint8_t outBit = (outByte >> bitPos) & 0x01;
    if (!cpha) {
      if (_mosi >= 0) digitalWrite(_mosi, outBit ? HIGH : LOW);
      if (_sck >= 0) digitalWrite(_sck, activeLvl);
      if (_miso >= 0 && digitalRead(_miso)) rx |= (uint8_t)(1U << bitPos);
      if (_sck >= 0) digitalWrite(_sck, idleLvl);
    } else {
      if (_sck >= 0) digitalWrite(_sck, activeLvl);
      if (_mosi >= 0) digitalWrite(_mosi, outBit ? HIGH : LOW);
      if (_sck >= 0) digitalWrite(_sck, idleLvl);
      if (_miso >= 0 && digitalRead(_miso)) rx |= (uint8_t)(1U << bitPos);
    }
  }
  return rx;
}

uint8_t Adafruit_SPIDevice::transfer(uint8_t send) {
  if (_spi) return _spi->transfer(send);
  return softTransfer(send);
}

void Adafruit_SPIDevice::transfer(uint8_t *buffer, size_t len) {
  for (size_t i = 0; i < len; i++) {
    buffer[i] = transfer(buffer[i]);
  }
}

bool Adafruit_SPIDevice::read(uint8_t *buffer, size_t len, uint8_t sendvalue) {
  beginTransactionWithAssertingCS();
  for (size_t i = 0; i < len; i++) {
    buffer[i] = transfer(sendvalue);
  }
  endTransactionWithDeassertingCS();
  return true;
}

bool Adafruit_SPIDevice::write(const uint8_t *buffer, size_t len,
                               const uint8_t *prefix_buffer, size_t prefix_len) {
  beginTransactionWithAssertingCS();
  if (prefix_buffer) {
    for (size_t i = 0; i < prefix_len; i++) transfer(prefix_buffer[i]);
  }
  if (buffer) {
    for (size_t i = 0; i < len; i++) transfer(buffer[i]);
  }
  endTransactionWithDeassertingCS();
  return true;
}

bool Adafruit_SPIDevice::write_then_read(const uint8_t *write_buffer, size_t write_len,
                                         uint8_t *read_buffer, size_t read_len,
                                         uint8_t sendvalue) {
  beginTransactionWithAssertingCS();
  if (write_buffer) {
    for (size_t i = 0; i < write_len; i++) transfer(write_buffer[i]);
  }
  if (read_buffer) {
    for (size_t i = 0; i < read_len; i++) read_buffer[i] = transfer(sendvalue);
  }
  endTransactionWithDeassertingCS();
  return true;
}

bool Adafruit_SPIDevice::write_and_read(uint8_t *buffer, size_t len) {
  beginTransactionWithAssertingCS();
  transfer(buffer, len);
  endTransactionWithDeassertingCS();
  return true;
}
