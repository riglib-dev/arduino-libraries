// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_SSD1306.h"
#include <stdlib.h>
#include <string.h>

namespace {
constexpr uint8_t I2C_TX_CHUNK = 16;

static inline void swapInt16(int16_t &a, int16_t &b) {
  int16_t t = a;
  a = b;
  b = t;
}
} // namespace

Adafruit_SSD1306::Adafruit_SSD1306(uint8_t w, uint8_t h, TwoWire *twi, int16_t rst_pin,
                                   uint32_t clkDuring, uint32_t clkAfter)
    : Adafruit_GFX(w, h),
      spi(nullptr),
      wire(twi ? twi : &Wire),
      buffer(nullptr),
      i2caddr(0),
      vccstate(SSD1306_SWITCHCAPVCC),
      page_end((int8_t)((h + 7) / 8 - 1)),
      mosiPin(-1),
      clkPin(-1),
      dcPin(-1),
      csPin(-1),
      rstPin(rst_pin),
      wireClk(clkDuring),
      restoreClk(clkAfter),
      spiSettings(8000000UL, MSBFIRST, SPI_MODE0),
      contrast(0xCF) {}

Adafruit_SSD1306::Adafruit_SSD1306(uint8_t w, uint8_t h, int16_t mosi_pin, int16_t sclk_pin,
                                   int16_t dc_pin, int16_t rst_pin, int16_t cs_pin)
    : Adafruit_GFX(w, h),
      spi(nullptr),
      wire(nullptr),
      buffer(nullptr),
      i2caddr(0),
      vccstate(SSD1306_SWITCHCAPVCC),
      page_end((int8_t)((h + 7) / 8 - 1)),
      mosiPin(mosi_pin),
      clkPin(sclk_pin),
      dcPin(dc_pin),
      csPin(cs_pin),
      rstPin(rst_pin),
      wireClk(400000UL),
      restoreClk(100000UL),
      spiSettings(8000000UL, MSBFIRST, SPI_MODE0),
      contrast(0xCF) {}

Adafruit_SSD1306::Adafruit_SSD1306(uint8_t w, uint8_t h, SPIClass *spi_ptr, int16_t dc_pin,
                                   int16_t rst_pin, int16_t cs_pin, uint32_t bitrate)
    : Adafruit_GFX(w, h),
      spi(spi_ptr ? spi_ptr : &SPI),
      wire(nullptr),
      buffer(nullptr),
      i2caddr(0),
      vccstate(SSD1306_SWITCHCAPVCC),
      page_end((int8_t)((h + 7) / 8 - 1)),
      mosiPin(-1),
      clkPin(-1),
      dcPin(dc_pin),
      csPin(cs_pin),
      rstPin(rst_pin),
      wireClk(400000UL),
      restoreClk(100000UL),
      spiSettings(bitrate, MSBFIRST, SPI_MODE0),
      contrast(0xCF) {}

Adafruit_SSD1306::Adafruit_SSD1306(int16_t rst_pin)
    : Adafruit_SSD1306(128, 64, &Wire, rst_pin) {}

Adafruit_SSD1306::~Adafruit_SSD1306() {
  if (buffer) {
    free(buffer);
    buffer = nullptr;
  }
}

void Adafruit_SSD1306::spiWriteByte(uint8_t d) {
  if (spi) {
    spi->transfer(d);
    return;
  }
  for (uint8_t mask = 0x80; mask != 0; mask >>= 1) {
    digitalWrite(mosiPin, (d & mask) ? HIGH : LOW);
    digitalWrite(clkPin, HIGH);
    digitalWrite(clkPin, LOW);
  }
}

void Adafruit_SSD1306::ssd1306_command1(uint8_t c) {
  if (wire) {
    wire->beginTransmission((uint8_t)i2caddr);
    wire->write((uint8_t)0x00); // Co = 0, D/C# = 0 (command stream)
    wire->write(c);
    wire->endTransmission();
  } else {
    if (spi) spi->beginTransaction(spiSettings);
    if (csPin >= 0) digitalWrite(csPin, LOW);
    if (dcPin >= 0) digitalWrite(dcPin, LOW);
    spiWriteByte(c);
    if (csPin >= 0) digitalWrite(csPin, HIGH);
    if (spi) spi->endTransaction();
  }
}

void Adafruit_SSD1306::ssd1306_commandList(const uint8_t *c, uint8_t n) {
  if (wire) {
    uint8_t offset = 0;
    while (offset < n) {
      uint8_t chunk = (uint8_t)(n - offset);
      if (chunk > I2C_TX_CHUNK) chunk = I2C_TX_CHUNK;
      wire->beginTransmission((uint8_t)i2caddr);
      wire->write((uint8_t)0x00);
      for (uint8_t i = 0; i < chunk; i++) {
        wire->write(c[offset + i]);
      }
      wire->endTransmission();
      offset = (uint8_t)(offset + chunk);
    }
  } else {
    if (spi) spi->beginTransaction(spiSettings);
    if (csPin >= 0) digitalWrite(csPin, LOW);
    if (dcPin >= 0) digitalWrite(dcPin, LOW);
    for (uint8_t i = 0; i < n; i++) {
      spiWriteByte(c[i]);
    }
    if (csPin >= 0) digitalWrite(csPin, HIGH);
    if (spi) spi->endTransaction();
  }
}

void Adafruit_SSD1306::ssd1306_command(uint8_t c) {
  if (wire) wire->setClock(wireClk);
  ssd1306_command1(c);
  if (wire) wire->setClock(restoreClk);
}

bool Adafruit_SSD1306::begin(uint8_t vcs, uint8_t addr, bool reset, bool periphBegin) {
  size_t bufLen = (size_t)WIDTH * (size_t)((HEIGHT + 7) / 8);
  if (!buffer) {
    buffer = (uint8_t *)malloc(bufLen);
    if (!buffer) return false;
  }
  memset(buffer, 0, bufLen);

  vccstate = vcs;
  if (wire) {
    i2caddr = addr ? (int8_t)addr : ((HEIGHT == 32) ? 0x3C : 0x3D);
    if (periphBegin) wire->begin();
  } else {
    if (dcPin >= 0) pinMode(dcPin, OUTPUT);
    if (csPin >= 0) {
      pinMode(csPin, OUTPUT);
      digitalWrite(csPin, HIGH);
    }
    if (spi) {
      if (periphBegin) spi->begin();
    } else {
      if (mosiPin >= 0) pinMode(mosiPin, OUTPUT);
      if (clkPin >= 0) {
        pinMode(clkPin, OUTPUT);
        digitalWrite(clkPin, LOW);
      }
    }
  }

  if (reset && rstPin >= 0) {
    pinMode(rstPin, OUTPUT);
    digitalWrite(rstPin, HIGH);
    delay(1);
    digitalWrite(rstPin, LOW);
    delay(10);
    digitalWrite(rstPin, HIGH);
  }

  if (wire) wire->setClock(wireClk);

  // Solomon Systech SSD1306 initialization sequence (Horizontal Addressing Mode)
  const uint8_t init1[] = {
      SSD1306_DISPLAYOFF,
      SSD1306_SETDISPLAYCLOCKDIV, 0x80,
      SSD1306_SETMULTIPLEX, (uint8_t)(HEIGHT - 1),
      SSD1306_SETDISPLAYOFFSET, 0x00,
      (uint8_t)(SSD1306_SETSTARTLINE | 0x00),
      SSD1306_CHARGEPUMP, (uint8_t)((vccstate == SSD1306_EXTERNALVCC) ? 0x10 : 0x14),
      SSD1306_MEMORYMODE, 0x00,
      (uint8_t)(SSD1306_SEGREMAP | 0x01),
      SSD1306_COMSCANDEC
  };
  ssd1306_commandList(init1, sizeof(init1));

  uint8_t comPins = 0x12;
  contrast = (vccstate == SSD1306_EXTERNALVCC) ? 0x9F : 0xCF;
  if (WIDTH == 128 && HEIGHT == 32) {
    comPins = 0x02;
    contrast = 0x8F;
  } else if (WIDTH == 96 && HEIGHT == 16) {
    comPins = 0x02;
    contrast = (vccstate == SSD1306_EXTERNALVCC) ? 0x10 : 0xAF;
  }

  const uint8_t init2[] = {
      SSD1306_SETCOMPINS, comPins,
      SSD1306_SETCONTRAST, contrast,
      SSD1306_SETPRECHARGE, (uint8_t)((vccstate == SSD1306_EXTERNALVCC) ? 0x22 : 0xF1),
      SSD1306_SETVCOMDETECT, 0x40,
      SSD1306_DISPLAYALLON_RESUME,
      SSD1306_NORMALDISPLAY,
      SSD1306_DEACTIVATE_SCROLL,
      SSD1306_DISPLAYON
  };
  ssd1306_commandList(init2, sizeof(init2));

  if (wire) wire->setClock(restoreClk);
  return true;
}

void Adafruit_SSD1306::clearDisplay() {
  if (buffer) {
    memset(buffer, 0, (size_t)WIDTH * (size_t)((HEIGHT + 7) / 8));
  }
}

void Adafruit_SSD1306::invertDisplay(bool i) {
  ssd1306_command(i ? SSD1306_INVERTDISPLAY : SSD1306_NORMALDISPLAY);
}

void Adafruit_SSD1306::dim(bool dimMode) {
  uint8_t c = dimMode ? 0 : contrast;
  const uint8_t seq[2] = {SSD1306_SETCONTRAST, c};
  if (wire) wire->setClock(wireClk);
  ssd1306_commandList(seq, 2);
  if (wire) wire->setClock(restoreClk);
}

void Adafruit_SSD1306::display() {
  if (!buffer) return;
  if (wire) wire->setClock(wireClk);

  const uint8_t dlist[] = {
      SSD1306_PAGEADDR, 0, (uint8_t)page_end,
      SSD1306_COLUMNADDR, 0, (uint8_t)(WIDTH - 1)
  };
  ssd1306_commandList(dlist, sizeof(dlist));

  size_t total = (size_t)WIDTH * (size_t)((HEIGHT + 7) / 8);
  if (wire) {
    size_t offset = 0;
    while (offset < total) {
      size_t chunk = total - offset;
      if (chunk > I2C_TX_CHUNK) chunk = I2C_TX_CHUNK;
      wire->beginTransmission((uint8_t)i2caddr);
      wire->write((uint8_t)0x40); // Co = 0, D/C# = 1 (GDDRAM data stream)
      wire->write(buffer + offset, chunk);
      wire->endTransmission();
      offset += chunk;
    }
    wire->setClock(restoreClk);
  } else {
    if (spi) spi->beginTransaction(spiSettings);
    if (csPin >= 0) digitalWrite(csPin, LOW);
    if (dcPin >= 0) digitalWrite(dcPin, HIGH);
    for (size_t i = 0; i < total; i++) {
      spiWriteByte(buffer[i]);
    }
    if (csPin >= 0) digitalWrite(csPin, HIGH);
    if (spi) spi->endTransaction();
  }
}

void Adafruit_SSD1306::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (!buffer || x < 0 || x >= width() || y < 0 || y >= height()) return;

  switch (getRotation()) {
    case 1:
      swapInt16(x, y);
      x = WIDTH - x - 1;
      break;
    case 2:
      x = WIDTH - x - 1;
      y = HEIGHT - y - 1;
      break;
    case 3:
      swapInt16(x, y);
      y = HEIGHT - y - 1;
      break;
    default:
      break;
  }

  uint8_t *cell = &buffer[x + (y >> 3) * WIDTH];
  uint8_t bit = (uint8_t)(1U << (y & 7));
  if (color == SSD1306_WHITE) *cell |= bit;
  else if (color == SSD1306_BLACK) *cell &= (uint8_t)(~bit);
  else *cell ^= bit;
}

bool Adafruit_SSD1306::getPixel(int16_t x, int16_t y) const {
  if (!buffer || x < 0 || x >= width() || y < 0 || y >= height()) return false;
  switch (rotation) {
    case 1:
      swapInt16(x, y);
      x = WIDTH - x - 1;
      break;
    case 2:
      x = WIDTH - x - 1;
      y = HEIGHT - y - 1;
      break;
    case 3:
      swapInt16(x, y);
      y = HEIGHT - y - 1;
      break;
    default:
      break;
  }
  return (buffer[x + (y >> 3) * WIDTH] & (1U << (y & 7))) != 0;
}

void Adafruit_SSD1306::drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
  bool swapped = false;
  switch (rotation) {
    case 1:
      swapped = true;
      swapInt16(x, y);
      x = WIDTH - x - 1;
      break;
    case 2:
      x = WIDTH - x - 1;
      y = HEIGHT - y - 1;
      x -= (w - 1);
      break;
    case 3:
      swapped = true;
      swapInt16(x, y);
      y = HEIGHT - y - 1;
      y -= (w - 1);
      break;
    default:
      break;
  }
  if (swapped) drawFastVLineInternal(x, y, w, color);
  else drawFastHLineInternal(x, y, w, color);
}

void Adafruit_SSD1306::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
  bool swapped = false;
  switch (rotation) {
    case 1:
      swapped = true;
      swapInt16(x, y);
      x = WIDTH - x - 1;
      x -= (h - 1);
      break;
    case 2:
      x = WIDTH - x - 1;
      y = HEIGHT - y - 1;
      y -= (h - 1);
      break;
    case 3:
      swapped = true;
      swapInt16(x, y);
      y = HEIGHT - y - 1;
      break;
    default:
      break;
  }
  if (swapped) drawFastHLineInternal(x, y, h, color);
  else drawFastVLineInternal(x, y, h, color);
}

void Adafruit_SSD1306::drawFastHLineInternal(int16_t x, int16_t y, int16_t w, uint16_t color) {
  if (!buffer || y < 0 || y >= HEIGHT || w <= 0) return;
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (x + w > WIDTH) w = WIDTH - x;
  if (w <= 0) return;

  uint8_t *p = &buffer[(y >> 3) * WIDTH + x];
  uint8_t mask = (uint8_t)(1U << (y & 7));
  if (color == SSD1306_WHITE) {
    for (int16_t i = 0; i < w; i++) p[i] |= mask;
  } else if (color == SSD1306_BLACK) {
    uint8_t inv = (uint8_t)(~mask);
    for (int16_t i = 0; i < w; i++) p[i] &= inv;
  } else {
    for (int16_t i = 0; i < w; i++) p[i] ^= mask;
  }
}

void Adafruit_SSD1306::drawFastVLineInternal(int16_t x, int16_t y, int16_t h, uint16_t color) {
  if (!buffer || x < 0 || x >= WIDTH || h <= 0) return;
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (y + h > HEIGHT) h = HEIGHT - y;
  if (h <= 0) return;

  for (int16_t py = y; py < y + h; py++) {
    uint8_t *cell = &buffer[(py >> 3) * WIDTH + x];
    uint8_t mask = (uint8_t)(1U << (py & 7));
    if (color == SSD1306_WHITE) *cell |= mask;
    else if (color == SSD1306_BLACK) *cell &= (uint8_t)(~mask);
    else *cell ^= mask;
  }
}

void Adafruit_SSD1306::startscrollright(uint8_t start, uint8_t stop) {
  const uint8_t cmd[] = {
      SSD1306_RIGHT_HORIZONTAL_SCROLL, 0x00, start, 0x00, stop, 0x00, 0xFF, SSD1306_ACTIVATE_SCROLL
  };
  if (wire) wire->setClock(wireClk);
  ssd1306_commandList(cmd, sizeof(cmd));
  if (wire) wire->setClock(restoreClk);
}

void Adafruit_SSD1306::startscrollleft(uint8_t start, uint8_t stop) {
  const uint8_t cmd[] = {
      SSD1306_LEFT_HORIZONTAL_SCROLL, 0x00, start, 0x00, stop, 0x00, 0xFF, SSD1306_ACTIVATE_SCROLL
  };
  if (wire) wire->setClock(wireClk);
  ssd1306_commandList(cmd, sizeof(cmd));
  if (wire) wire->setClock(restoreClk);
}

void Adafruit_SSD1306::startscrolldiagright(uint8_t start, uint8_t stop) {
  const uint8_t cmd[] = {
      SSD1306_SET_VERTICAL_SCROLL_AREA, 0x00, (uint8_t)HEIGHT,
      SSD1306_VERTICAL_AND_RIGHT_HORIZONTAL_SCROLL, 0x00, start, 0x00, stop, 0x01,
      SSD1306_ACTIVATE_SCROLL
  };
  if (wire) wire->setClock(wireClk);
  ssd1306_commandList(cmd, sizeof(cmd));
  if (wire) wire->setClock(restoreClk);
}

void Adafruit_SSD1306::startscrolldiagleft(uint8_t start, uint8_t stop) {
  const uint8_t cmd[] = {
      SSD1306_SET_VERTICAL_SCROLL_AREA, 0x00, (uint8_t)HEIGHT,
      SSD1306_VERTICAL_AND_LEFT_HORIZONTAL_SCROLL, 0x00, start, 0x00, stop, 0x01,
      SSD1306_ACTIVATE_SCROLL
  };
  if (wire) wire->setClock(wireClk);
  ssd1306_commandList(cmd, sizeof(cmd));
  if (wire) wire->setClock(restoreClk);
}

void Adafruit_SSD1306::stopscroll() {
  ssd1306_command(SSD1306_DEACTIVATE_SCROLL);
}
