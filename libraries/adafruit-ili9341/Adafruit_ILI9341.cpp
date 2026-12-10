// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_ILI9341.h"

namespace {
constexpr uint8_t MADCTL_MY = 0x80;
constexpr uint8_t MADCTL_MX = 0x40;
constexpr uint8_t MADCTL_MV = 0x20;
constexpr uint8_t MADCTL_BGR = 0x08;
} // namespace

Adafruit_ILI9341::Adafruit_ILI9341(int16_t cs, int16_t dc, int16_t rst)
    : Adafruit_SPITFT(ILI9341_TFTWIDTH, ILI9341_TFTHEIGHT, cs, dc, rst),
      _mosi(-1),
      _sclk(-1),
      _miso(-1),
      _softSpi(false) {}

Adafruit_ILI9341::Adafruit_ILI9341(int16_t cs, int16_t dc, int16_t mosi, int16_t sclk, int16_t rst,
                                   int16_t miso)
    : Adafruit_SPITFT(ILI9341_TFTWIDTH, ILI9341_TFTHEIGHT, nullptr, cs, dc, rst),
      _mosi(mosi),
      _sclk(sclk),
      _miso(miso),
      _softSpi(true) {}

Adafruit_ILI9341::Adafruit_ILI9341(SPIClass *spiClass, int16_t dc, int16_t cs, int16_t rst)
    : Adafruit_SPITFT(ILI9341_TFTWIDTH, ILI9341_TFTHEIGHT, spiClass, cs, dc, rst),
      _mosi(-1),
      _sclk(-1),
      _miso(-1),
      _softSpi(false) {}

uint8_t Adafruit_ILI9341::transferByte(uint8_t b) {
  if (!_softSpi) {
    return _spi ? _spi->transfer(b) : 0xFF;
  }
  uint8_t rx = 0;
  for (uint8_t mask = 0x80; mask != 0; mask >>= 1) {
    digitalWrite(_mosi, (b & mask) ? HIGH : LOW);
    digitalWrite(_sclk, HIGH);
    if (_miso >= 0 && digitalRead(_miso)) rx |= mask;
    digitalWrite(_sclk, LOW);
  }
  return rx;
}

void Adafruit_ILI9341::startWrite() {
  if (!_softSpi && _spi) {
    _spi->beginTransaction(SPISettings(_freq, MSBFIRST, _spiMode));
  }
  if (_cs >= 0) digitalWrite(_cs, LOW);
}

void Adafruit_ILI9341::endWrite() {
  if (_cs >= 0) digitalWrite(_cs, HIGH);
  if (!_softSpi && _spi) {
    _spi->endTransaction();
  }
}

void Adafruit_ILI9341::writeCmd(uint8_t cmd) {
  if (_dc >= 0) digitalWrite(_dc, LOW);
  transferByte(cmd);
  if (_dc >= 0) digitalWrite(_dc, HIGH);
}

void Adafruit_ILI9341::writeData(uint8_t data) {
  transferByte(data);
}

void Adafruit_ILI9341::begin(uint32_t freq) {
  if (freq > 0) _freq = freq;
  if (_softSpi) {
    if (_cs >= 0) {
      pinMode(_cs, OUTPUT);
      digitalWrite(_cs, HIGH);
    }
    if (_dc >= 0) {
      pinMode(_dc, OUTPUT);
      digitalWrite(_dc, HIGH);
    }
    if (_mosi >= 0) {
      pinMode(_mosi, OUTPUT);
      digitalWrite(_mosi, LOW);
    }
    if (_sclk >= 0) {
      pinMode(_sclk, OUTPUT);
      digitalWrite(_sclk, LOW);
    }
    if (_miso >= 0) {
      pinMode(_miso, INPUT);
    }
    if (_rst >= 0) {
      pinMode(_rst, OUTPUT);
      digitalWrite(_rst, HIGH);
      delay(5);
      digitalWrite(_rst, LOW);
      delay(20);
      digitalWrite(_rst, HIGH);
      delay(150);
    }
  } else {
    initSPI(_freq, SPI_MODE0);
  }

  startWrite();
  if (_rst < 0) {
    writeCmd(ILI9341_SWRESET);
    endWrite();
    delay(5);
    startWrite();
  }
  writeCmd(ILI9341_PIXFMT);
  writeData(0x55); // 16-bit RGB565
  writeCmd(ILI9341_MADCTL);
  writeData(MADCTL_MX | MADCTL_BGR);
  writeCmd(ILI9341_SLPOUT);
  endWrite();

  delay(5);

  startWrite();
  writeCmd(ILI9341_NORON);
  writeCmd(ILI9341_DISPON);
  endWrite();

  rotation = 0;
  _width = ILI9341_TFTWIDTH;
  _height = ILI9341_TFTHEIGHT;
}

void Adafruit_ILI9341::setRotation(uint8_t r) {
  rotation = r & 0x03;
  uint8_t madctl = MADCTL_MX | MADCTL_BGR;
  switch (rotation) {
    case 0:
      madctl = MADCTL_MX | MADCTL_BGR;
      _width = ILI9341_TFTWIDTH;
      _height = ILI9341_TFTHEIGHT;
      break;
    case 1:
      madctl = MADCTL_MV | MADCTL_BGR;
      _width = ILI9341_TFTHEIGHT;
      _height = ILI9341_TFTWIDTH;
      break;
    case 2:
      madctl = MADCTL_MY | MADCTL_BGR;
      _width = ILI9341_TFTWIDTH;
      _height = ILI9341_TFTHEIGHT;
      break;
    case 3:
      madctl = MADCTL_MX | MADCTL_MY | MADCTL_MV | MADCTL_BGR;
      _width = ILI9341_TFTHEIGHT;
      _height = ILI9341_TFTWIDTH;
      break;
  }
  startWrite();
  writeCmd(ILI9341_MADCTL);
  writeData(madctl);
  endWrite();
}

void Adafruit_ILI9341::invertDisplay(bool i) {
  startWrite();
  writeCmd(i ? ILI9341_INVON : ILI9341_INVOFF);
  endWrite();
}

void Adafruit_ILI9341::scrollTo(uint16_t y) {
  startWrite();
  writeCmd(ILI9341_VSCRSADD);
  writeData((uint8_t)(y >> 8));
  writeData((uint8_t)(y & 0xFF));
  endWrite();
}

void Adafruit_ILI9341::setScrollMargins(uint16_t top, uint16_t bottom) {
  if (top + bottom > ILI9341_TFTHEIGHT) return;
  uint16_t middle = (uint16_t)(ILI9341_TFTHEIGHT - top - bottom);
  startWrite();
  writeCmd(ILI9341_VSCRDEF);
  writeData((uint8_t)(top >> 8));
  writeData((uint8_t)(top & 0xFF));
  writeData((uint8_t)(middle >> 8));
  writeData((uint8_t)(middle & 0xFF));
  writeData((uint8_t)(bottom >> 8));
  writeData((uint8_t)(bottom & 0xFF));
  endWrite();
}

void Adafruit_ILI9341::setAddrWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  if (w == 0 || h == 0) return;
  uint16_t x2 = (uint16_t)(x + w - 1);
  uint16_t y2 = (uint16_t)(y + h - 1);
  writeCmd(ILI9341_CASET);
  writeData((uint8_t)(x >> 8));
  writeData((uint8_t)(x & 0xFF));
  writeData((uint8_t)(x2 >> 8));
  writeData((uint8_t)(x2 & 0xFF));
  writeCmd(ILI9341_PASET);
  writeData((uint8_t)(y >> 8));
  writeData((uint8_t)(y & 0xFF));
  writeData((uint8_t)(y2 >> 8));
  writeData((uint8_t)(y2 & 0xFF));
  writeCmd(ILI9341_RAMWR);
}

void Adafruit_ILI9341::writeColorRun(uint16_t color, uint32_t count) {
  uint8_t hi = (uint8_t)(color >> 8);
  uint8_t lo = (uint8_t)(color & 0xFF);
  while (count--) {
    transferByte(hi);
    transferByte(lo);
  }
}

void Adafruit_ILI9341::writePixel(int16_t x, int16_t y, uint16_t color) {
  if (x < 0 || y < 0 || x >= _width || y >= _height) return;
  setAddrWindow((uint16_t)x, (uint16_t)y, 1, 1);
  transferByte((uint8_t)(color >> 8));
  transferByte((uint8_t)(color & 0xFF));
}

void Adafruit_ILI9341::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (x < 0 || y < 0 || x >= _width || y >= _height) return;
  startWrite();
  writePixel(x, y, color);
  endWrite();
}

void Adafruit_ILI9341::writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  if (w <= 0 || h <= 0) return;
  if (x >= _width || y >= _height) return;
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (w <= 0 || h <= 0) return;
  if (x + w > _width) w = _width - x;
  if (y + h > _height) h = _height - y;
  setAddrWindow((uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h);
  writeColorRun(color, (uint32_t)w * (uint32_t)h);
}

void Adafruit_ILI9341::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  startWrite();
  writeFillRect(x, y, w, h, color);
  endWrite();
}

void Adafruit_ILI9341::fillScreen(uint16_t color) {
  fillRect(0, 0, _width, _height, color);
}

void Adafruit_ILI9341::writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
  writeFillRect(x, y, 1, h, color);
}

void Adafruit_ILI9341::writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
  writeFillRect(x, y, w, 1, color);
}

void Adafruit_ILI9341::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
  fillRect(x, y, 1, h, color);
}

void Adafruit_ILI9341::drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
  fillRect(x, y, w, 1, color);
}

void Adafruit_ILI9341::pushColor(uint16_t color) {
  startWrite();
  transferByte((uint8_t)(color >> 8));
  transferByte((uint8_t)(color & 0xFF));
  endWrite();
}

uint8_t Adafruit_ILI9341::readcommand8(uint8_t commandByte, uint8_t index) {
  startWrite();
  writeCmd(commandByte);
  uint8_t result = 0;
  for (uint8_t i = 0; i <= index; i++) {
    result = transferByte(0x00);
  }
  endWrite();
  return result;
}
