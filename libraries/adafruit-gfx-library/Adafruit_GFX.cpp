// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_GFX.h"
#include "riglib_font5x7.h"
#include <stdlib.h>
#include <string.h>

namespace {
static inline void swap16(int16_t &a, int16_t &b) {
  int16_t t = a;
  a = b;
  b = t;
}

static inline int16_t iabs16(int16_t v) {
  return v < 0 ? (int16_t)(-v) : v;
}
} // namespace

Adafruit_GFX::Adafruit_GFX(int16_t w, int16_t h)
    : WIDTH(w),
      HEIGHT(h),
      _width(w),
      _height(h),
      cursor_x(0),
      cursor_y(0),
      textcolor(0xFFFF),
      textbgcolor(0xFFFF),
      textsize_x(1),
      textsize_y(1),
      rotation(0),
      wrap(true),
      _cp437(false),
      gfxFont(nullptr) {}

void Adafruit_GFX::startWrite() {}
void Adafruit_GFX::endWrite() {}

void Adafruit_GFX::writePixel(int16_t x, int16_t y, uint16_t color) {
  drawPixel(x, y, color);
}

void Adafruit_GFX::writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
  drawFastVLine(x, y, h, color);
}

void Adafruit_GFX::writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
  drawFastHLine(x, y, w, color);
}

void Adafruit_GFX::writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  fillRect(x, y, w, h, color);
}

void Adafruit_GFX::writeLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
  // Classic Bresenham integer line rasterizer
  bool steep = iabs16((int16_t)(y1 - y0)) > iabs16((int16_t)(x1 - x0));
  if (steep) {
    swap16(x0, y0);
    swap16(x1, y1);
  }
  if (x0 > x1) {
    swap16(x0, x1);
    swap16(y0, y1);
  }
  int16_t dx = (int16_t)(x1 - x0);
  int16_t dy = iabs16((int16_t)(y1 - y0));
  int16_t err = dx / 2;
  int16_t ystep = (y0 < y1) ? 1 : -1;

  for (; x0 <= x1; x0++) {
    if (steep) writePixel(y0, x0, color);
    else writePixel(x0, y0, color);
    err -= dy;
    if (err < 0) {
      y0 += ystep;
      err += dx;
    }
  }
}

void Adafruit_GFX::drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) {
  startWrite();
  for (int16_t i = 0; i < h; i++) writePixel(x, (int16_t)(y + i), color);
  endWrite();
}

void Adafruit_GFX::drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) {
  startWrite();
  for (int16_t i = 0; i < w; i++) writePixel((int16_t)(x + i), y, color);
  endWrite();
}

void Adafruit_GFX::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  startWrite();
  for (int16_t i = x; i < x + w; i++) {
    writeFastVLine(i, y, h, color);
  }
  endWrite();
}

void Adafruit_GFX::fillScreen(uint16_t color) {
  fillRect(0, 0, _width, _height, color);
}

void Adafruit_GFX::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
  if (x0 == x1) {
    if (y0 > y1) swap16(y0, y1);
    drawFastVLine(x0, y0, (int16_t)(y1 - y0 + 1), color);
  } else if (y0 == y1) {
    if (x0 > x1) swap16(x0, x1);
    drawFastHLine(x0, y0, (int16_t)(x1 - x0 + 1), color);
  } else {
    startWrite();
    writeLine(x0, y0, x1, y1, color);
    endWrite();
  }
}

void Adafruit_GFX::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
  startWrite();
  writeFastHLine(x, y, w, color);
  writeFastHLine(x, (int16_t)(y + h - 1), w, color);
  writeFastVLine(x, y, h, color);
  writeFastVLine((int16_t)(x + w - 1), y, h, color);
  endWrite();
}

void Adafruit_GFX::setRotation(uint8_t r) {
  rotation = r & 3U;
  if (rotation == 0 || rotation == 2) {
    _width = WIDTH;
    _height = HEIGHT;
  } else {
    _width = HEIGHT;
    _height = WIDTH;
  }
}

void Adafruit_GFX::invertDisplay(bool /*i*/) {}

void Adafruit_GFX::drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) {
  int16_t f = (int16_t)(1 - r);
  int16_t ddF_x = 1;
  int16_t ddF_y = (int16_t)(-2 * r);
  int16_t x = 0;
  int16_t y = r;

  startWrite();
  writePixel(x0, (int16_t)(y0 + r), color);
  writePixel(x0, (int16_t)(y0 - r), color);
  writePixel((int16_t)(x0 + r), y0, color);
  writePixel((int16_t)(x0 - r), y0, color);

  while (x < y) {
    if (f >= 0) {
      y--;
      ddF_y += 2;
      f += ddF_y;
    }
    x++;
    ddF_x += 2;
    f += ddF_x;

    writePixel((int16_t)(x0 + x), (int16_t)(y0 + y), color);
    writePixel((int16_t)(x0 - x), (int16_t)(y0 + y), color);
    writePixel((int16_t)(x0 + x), (int16_t)(y0 - y), color);
    writePixel((int16_t)(x0 - x), (int16_t)(y0 - y), color);
    writePixel((int16_t)(x0 + y), (int16_t)(y0 + x), color);
    writePixel((int16_t)(x0 - y), (int16_t)(y0 + x), color);
    writePixel((int16_t)(x0 + y), (int16_t)(y0 - x), color);
    writePixel((int16_t)(x0 - y), (int16_t)(y0 - x), color);
  }
  endWrite();
}

void Adafruit_GFX::drawCircleHelper(int16_t x0, int16_t y0, int16_t r, uint8_t cornername,
                                    uint16_t color) {
  int16_t f = (int16_t)(1 - r);
  int16_t ddF_x = 1;
  int16_t ddF_y = (int16_t)(-2 * r);
  int16_t x = 0;
  int16_t y = r;

  while (x < y) {
    if (f >= 0) {
      y--;
      ddF_y += 2;
      f += ddF_y;
    }
    x++;
    ddF_x += 2;
    f += ddF_x;
    if (cornername & 0x04) {
      writePixel((int16_t)(x0 + x), (int16_t)(y0 + y), color);
      writePixel((int16_t)(x0 + y), (int16_t)(y0 + x), color);
    }
    if (cornername & 0x02) {
      writePixel((int16_t)(x0 + x), (int16_t)(y0 - y), color);
      writePixel((int16_t)(x0 + y), (int16_t)(y0 - x), color);
    }
    if (cornername & 0x08) {
      writePixel((int16_t)(x0 - y), (int16_t)(y0 + x), color);
      writePixel((int16_t)(x0 - x), (int16_t)(y0 + y), color);
    }
    if (cornername & 0x01) {
      writePixel((int16_t)(x0 - y), (int16_t)(y0 - x), color);
      writePixel((int16_t)(x0 - x), (int16_t)(y0 - y), color);
    }
  }
}

void Adafruit_GFX::fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) {
  startWrite();
  writeFastVLine(x0, (int16_t)(y0 - r), (int16_t)(2 * r + 1), color);
  fillCircleHelper(x0, y0, r, 3, 0, color);
  endWrite();
}

void Adafruit_GFX::fillCircleHelper(int16_t x0, int16_t y0, int16_t r, uint8_t corners,
                                    int16_t delta, uint16_t color) {
  int16_t f = (int16_t)(1 - r);
  int16_t ddF_x = 1;
  int16_t ddF_y = (int16_t)(-2 * r);
  int16_t x = 0;
  int16_t y = r;
  int16_t px = x;
  int16_t py = y;

  delta++;
  while (x < y) {
    if (f >= 0) {
      y--;
      ddF_y += 2;
      f += ddF_y;
    }
    x++;
    ddF_x += 2;
    f += ddF_x;

    if (x < (y + 1)) {
      if (corners & 1) writeFastVLine((int16_t)(x0 + x), (int16_t)(y0 - y), (int16_t)(2 * y + delta), color);
      if (corners & 2) writeFastVLine((int16_t)(x0 - x), (int16_t)(y0 - y), (int16_t)(2 * y + delta), color);
    }
    if (y != py) {
      if (corners & 1) writeFastVLine((int16_t)(x0 + py), (int16_t)(y0 - px), (int16_t)(2 * px + delta), color);
      if (corners & 2) writeFastVLine((int16_t)(x0 - py), (int16_t)(y0 - px), (int16_t)(2 * px + delta), color);
      py = y;
    }
    px = x;
  }
}

void Adafruit_GFX::drawTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2,
                                int16_t y2, uint16_t color) {
  drawLine(x0, y0, x1, y1, color);
  drawLine(x1, y1, x2, y2, color);
  drawLine(x2, y2, x0, y0, color);
}

void Adafruit_GFX::fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2,
                                int16_t y2, uint16_t color) {
  if (y0 > y1) { swap16(y0, y1); swap16(x0, x1); }
  if (y1 > y2) { swap16(y2, y1); swap16(x2, x1); }
  if (y0 > y1) { swap16(y0, y1); swap16(x0, x1); }

  startWrite();
  if (y0 == y2) {
    int16_t a = x0, b = x0;
    if (x1 < a) a = x1; else if (x1 > b) b = x1;
    if (x2 < a) a = x2; else if (x2 > b) b = x2;
    writeFastHLine(a, y0, (int16_t)(b - a + 1), color);
    endWrite();
    return;
  }

  int16_t dx01 = (int16_t)(x1 - x0), dy01 = (int16_t)(y1 - y0);
  int16_t dx02 = (int16_t)(x2 - x0), dy02 = (int16_t)(y2 - y0);
  int16_t dx12 = (int16_t)(x2 - x1), dy12 = (int16_t)(y2 - y1);
  int32_t sa = 0, sb = 0;
  int16_t last = (y1 == y2) ? y1 : (int16_t)(y1 - 1);

  int16_t y;
  for (y = y0; y <= last; y++) {
    int16_t a = (int16_t)(x0 + sa / dy01);
    int16_t b = (int16_t)(x0 + sb / dy02);
    sa += dx01;
    sb += dx02;
    if (a > b) swap16(a, b);
    writeFastHLine(a, y, (int16_t)(b - a + 1), color);
  }

  sa = (int32_t)dx12 * (y - y1);
  sb = (int32_t)dx02 * (y - y0);
  for (; y <= y2; y++) {
    int16_t a = (int16_t)(x1 + sa / dy12);
    int16_t b = (int16_t)(x0 + sb / dy02);
    sa += dx12;
    sb += dx02;
    if (a > b) swap16(a, b);
    writeFastHLine(a, y, (int16_t)(b - a + 1), color);
  }
  endWrite();
}

void Adafruit_GFX::drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r,
                                 uint16_t color) {
  int16_t maxRadius = ((w < h) ? w : h) / 2;
  if (r > maxRadius) r = maxRadius;
  startWrite();
  writeFastHLine((int16_t)(x + r), y, (int16_t)(w - 2 * r), color);
  writeFastHLine((int16_t)(x + r), (int16_t)(y + h - 1), (int16_t)(w - 2 * r), color);
  writeFastVLine(x, (int16_t)(y + r), (int16_t)(h - 2 * r), color);
  writeFastVLine((int16_t)(x + w - 1), (int16_t)(y + r), (int16_t)(h - 2 * r), color);
  drawCircleHelper((int16_t)(x + r), (int16_t)(y + r), r, 1, color);
  drawCircleHelper((int16_t)(x + w - r - 1), (int16_t)(y + r), r, 2, color);
  drawCircleHelper((int16_t)(x + w - r - 1), (int16_t)(y + h - r - 1), r, 4, color);
  drawCircleHelper((int16_t)(x + r), (int16_t)(y + h - r - 1), r, 8, color);
  endWrite();
}

void Adafruit_GFX::fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r,
                                 uint16_t color) {
  int16_t maxRadius = ((w < h) ? w : h) / 2;
  if (r > maxRadius) r = maxRadius;
  startWrite();
  writeFillRect((int16_t)(x + r), y, (int16_t)(w - 2 * r), h, color);
  fillCircleHelper((int16_t)(x + w - r - 1), (int16_t)(y + r), r, 1, (int16_t)(h - 2 * r - 1), color);
  fillCircleHelper((int16_t)(x + r), (int16_t)(y + r), r, 2, (int16_t)(h - 2 * r - 1), color);
  endWrite();
}

void Adafruit_GFX::drawBitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w, int16_t h,
                              uint16_t color) {
  int16_t byteWidth = (int16_t)((w + 7) / 8);
  uint8_t b = 0;
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      if ((i & 7) == 0) b = pgm_read_byte(&bitmap[j * byteWidth + (i >> 3)]);
      else b <<= 1;
      if (b & 0x80U) writePixel((int16_t)(x + i), y, color);
    }
  }
  endWrite();
}

void Adafruit_GFX::drawBitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w, int16_t h,
                              uint16_t color, uint16_t bg) {
  int16_t byteWidth = (int16_t)((w + 7) / 8);
  uint8_t b = 0;
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      if ((i & 7) == 0) b = pgm_read_byte(&bitmap[j * byteWidth + (i >> 3)]);
      else b <<= 1;
      writePixel((int16_t)(x + i), y, (b & 0x80U) ? color : bg);
    }
  }
  endWrite();
}

void Adafruit_GFX::drawBitmap(int16_t x, int16_t y, uint8_t *bitmap, int16_t w, int16_t h,
                              uint16_t color) {
  int16_t byteWidth = (int16_t)((w + 7) / 8);
  uint8_t b = 0;
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      if ((i & 7) == 0) b = bitmap[j * byteWidth + (i >> 3)];
      else b <<= 1;
      if (b & 0x80U) writePixel((int16_t)(x + i), y, color);
    }
  }
  endWrite();
}

void Adafruit_GFX::drawBitmap(int16_t x, int16_t y, uint8_t *bitmap, int16_t w, int16_t h,
                              uint16_t color, uint16_t bg) {
  int16_t byteWidth = (int16_t)((w + 7) / 8);
  uint8_t b = 0;
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      if ((i & 7) == 0) b = bitmap[j * byteWidth + (i >> 3)];
      else b <<= 1;
      writePixel((int16_t)(x + i), y, (b & 0x80U) ? color : bg);
    }
  }
  endWrite();
}

void Adafruit_GFX::drawXBitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w, int16_t h,
                               uint16_t color) {
  int16_t byteWidth = (int16_t)((w + 7) / 8);
  uint8_t b = 0;
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      if ((i & 7) == 0) b = pgm_read_byte(&bitmap[j * byteWidth + (i >> 3)]);
      else b >>= 1;
      if (b & 0x01U) writePixel((int16_t)(x + i), y, color);
    }
  }
  endWrite();
}

void Adafruit_GFX::drawGrayscaleBitmap(int16_t x, int16_t y, const uint8_t bitmap[], int16_t w,
                                       int16_t h) {
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      writePixel((int16_t)(x + i), y, pgm_read_byte(&bitmap[j * w + i]));
    }
  }
  endWrite();
}

void Adafruit_GFX::drawGrayscaleBitmap(int16_t x, int16_t y, uint8_t *bitmap, int16_t w,
                                       int16_t h) {
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      writePixel((int16_t)(x + i), y, bitmap[j * w + i]);
    }
  }
  endWrite();
}

void Adafruit_GFX::drawRGBBitmap(int16_t x, int16_t y, const uint16_t bitmap[], int16_t w,
                                 int16_t h) {
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      writePixel((int16_t)(x + i), y, pgm_read_word(&bitmap[j * w + i]));
    }
  }
  endWrite();
}

void Adafruit_GFX::drawRGBBitmap(int16_t x, int16_t y, uint16_t *bitmap, int16_t w, int16_t h) {
  startWrite();
  for (int16_t j = 0; j < h; j++, y++) {
    for (int16_t i = 0; i < w; i++) {
      writePixel((int16_t)(x + i), y, bitmap[j * w + i]);
    }
  }
  endWrite();
}

void Adafruit_GFX::drawChar(int16_t x, int16_t y, unsigned char c, uint16_t color, uint16_t bg,
                            uint8_t size) {
  drawChar(x, y, c, color, bg, size, size);
}

void Adafruit_GFX::drawChar(int16_t x, int16_t y, unsigned char c, uint16_t color, uint16_t bg,
                            uint8_t size_x, uint8_t size_y) {
  if (!gfxFont) {
    if ((x >= _width) || (y >= _height) || ((x + 6 * size_x - 1) < 0) ||
        ((y + 8 * size_y - 1) < 0)) {
      return;
    }
    uint8_t glyphIdx = (c >= 0x20 && c <= 0x7E) ? (uint8_t)(c - 0x20) : 0;
    startWrite();
    for (int8_t i = 0; i < 5; i++) {
      uint8_t col = pgm_read_byte(&RIGLIB_FONT_5X7[glyphIdx][i]);
      for (int8_t j = 0; j < 8; j++, col >>= 1) {
        if (col & 1U) {
          if (size_x == 1 && size_y == 1) writePixel((int16_t)(x + i), (int16_t)(y + j), color);
          else writeFillRect((int16_t)(x + i * size_x), (int16_t)(y + j * size_y), size_x, size_y, color);
        } else if (bg != color) {
          if (size_x == 1 && size_y == 1) writePixel((int16_t)(x + i), (int16_t)(y + j), bg);
          else writeFillRect((int16_t)(x + i * size_x), (int16_t)(y + j * size_y), size_x, size_y, bg);
        }
      }
    }
    if (bg != color) {
      if (size_x == 1 && size_y == 1) writeFastVLine((int16_t)(x + 5), y, 8, bg);
      else writeFillRect((int16_t)(x + 5 * size_x), y, size_x, (int16_t)(8 * size_y), bg);
    }
    endWrite();
  } else {
    c -= (uint8_t)pgm_read_word(&gfxFont->first);
    GFXglyph *glyph = ((GFXglyph *)pgm_read_ptr(&gfxFont->glyph)) + c;
    uint8_t *bitmap = (uint8_t *)pgm_read_ptr(&gfxFont->bitmap);
    uint16_t bo = pgm_read_word(&glyph->bitmapOffset);
    uint8_t w = pgm_read_byte(&glyph->width);
    uint8_t h = pgm_read_byte(&glyph->height);
    int8_t xo = (int8_t)pgm_read_byte(&glyph->xOffset);
    int8_t yo = (int8_t)pgm_read_byte(&glyph->yOffset);
    uint8_t bits = 0, bit = 0;

    startWrite();
    for (uint8_t yy = 0; yy < h; yy++) {
      for (uint8_t xx = 0; xx < w; xx++) {
        if ((bit++ & 7) == 0) bits = pgm_read_byte(&bitmap[bo++]);
        if (bits & 0x80U) {
          if (size_x == 1 && size_y == 1) {
            writePixel((int16_t)(x + xo + xx), (int16_t)(y + yo + yy), color);
          } else {
            writeFillRect((int16_t)(x + (xo + xx) * size_x), (int16_t)(y + (yo + yy) * size_y),
                          size_x, size_y, color);
          }
        }
        bits <<= 1;
      }
    }
    endWrite();
  }
}

size_t Adafruit_GFX::write(uint8_t c) {
  if (!gfxFont) {
    if (c == '\n') {
      cursor_x = 0;
      cursor_y += (int16_t)(textsize_y * 8);
    } else if (c != '\r') {
      if (wrap && ((cursor_x + textsize_x * 6) > _width)) {
        cursor_x = 0;
        cursor_y += (int16_t)(textsize_y * 8);
      }
      drawChar(cursor_x, cursor_y, c, textcolor, textbgcolor, textsize_x, textsize_y);
      cursor_x += (int16_t)(textsize_x * 6);
    }
  } else {
    if (c == '\n') {
      cursor_x = 0;
      cursor_y += (int16_t)textsize_y * (uint8_t)pgm_read_byte(&gfxFont->yAdvance);
    } else if (c != '\r') {
      uint16_t first = pgm_read_word(&gfxFont->first);
      uint16_t last = pgm_read_word(&gfxFont->last);
      if (c >= first && c <= last) {
        GFXglyph *glyph = ((GFXglyph *)pgm_read_ptr(&gfxFont->glyph)) + (c - first);
        uint8_t w = pgm_read_byte(&glyph->width);
        uint8_t h = pgm_read_byte(&glyph->height);
        if (w > 0 && h > 0) {
          int8_t xo = (int8_t)pgm_read_byte(&glyph->xOffset);
          if (wrap && ((cursor_x + textsize_x * (xo + w)) > _width)) {
            cursor_x = 0;
            cursor_y += (int16_t)textsize_y * (uint8_t)pgm_read_byte(&gfxFont->yAdvance);
          }
          drawChar(cursor_x, cursor_y, c, textcolor, textbgcolor, textsize_x, textsize_y);
        }
        cursor_x += (int16_t)(pgm_read_byte(&glyph->xAdvance) * textsize_x);
      }
    }
  }
  return 1;
}

void Adafruit_GFX::setTextSize(uint8_t s) {
  setTextSize(s, s);
}

void Adafruit_GFX::setTextSize(uint8_t sx, uint8_t sy) {
  textsize_x = (sx > 0) ? sx : 1;
  textsize_y = (sy > 0) ? sy : 1;
}

void Adafruit_GFX::setFont(const GFXfont *f) {
  if (f && !gfxFont) cursor_y += 6;
  else if (!f && gfxFont) cursor_y -= 6;
  gfxFont = const_cast<GFXfont *>(f);
}

void Adafruit_GFX::charBounds(unsigned char c, int16_t *x, int16_t *y, int16_t *minx,
                              int16_t *miny, int16_t *maxx, int16_t *maxy) {
  if (!gfxFont) {
    if (c == '\n') {
      *x = 0;
      *y += (int16_t)(textsize_y * 8);
    } else if (c != '\r') {
      if (wrap && ((*x + textsize_x * 6) > _width)) {
        *x = 0;
        *y += (int16_t)(textsize_y * 8);
      }
      int16_t x2 = (int16_t)(*x + textsize_x * 6 - 1);
      int16_t y2 = (int16_t)(*y + textsize_y * 8 - 1);
      if (x2 > *maxx) *maxx = x2;
      if (y2 > *maxy) *maxy = y2;
      if (*x < *minx) *minx = *x;
      if (*y < *miny) *miny = *y;
      *x += (int16_t)(textsize_x * 6);
    }
  } else {
    if (c == '\n') {
      *x = 0;
      *y += (int16_t)textsize_y * (uint8_t)pgm_read_byte(&gfxFont->yAdvance);
    } else if (c != '\r') {
      uint16_t first = pgm_read_word(&gfxFont->first);
      uint16_t last = pgm_read_word(&gfxFont->last);
      if (c >= first && c <= last) {
        GFXglyph *glyph = ((GFXglyph *)pgm_read_ptr(&gfxFont->glyph)) + (c - first);
        uint8_t gw = pgm_read_byte(&glyph->width);
        uint8_t gh = pgm_read_byte(&glyph->height);
        uint8_t xa = pgm_read_byte(&glyph->xAdvance);
        int8_t xo = (int8_t)pgm_read_byte(&glyph->xOffset);
        int8_t yo = (int8_t)pgm_read_byte(&glyph->yOffset);
        if (wrap && ((*x + ((xo + gw) * textsize_x)) > _width)) {
          *x = 0;
          *y += (int16_t)textsize_y * (uint8_t)pgm_read_byte(&gfxFont->yAdvance);
        }
        int16_t x1 = (int16_t)(*x + xo * textsize_x);
        int16_t y1 = (int16_t)(*y + yo * textsize_y);
        int16_t x2 = (int16_t)(x1 + gw * textsize_x - 1);
        int16_t y2 = (int16_t)(y1 + gh * textsize_y - 1);
        if (x1 < *minx) *minx = x1;
        if (y1 < *miny) *miny = y1;
        if (x2 > *maxx) *maxx = x2;
        if (y2 > *maxy) *maxy = y2;
        *x += (int16_t)(xa * textsize_x);
      }
    }
  }
}

void Adafruit_GFX::getTextBounds(const char *str, int16_t x, int16_t y, int16_t *x1, int16_t *y1,
                                 uint16_t *w, uint16_t *h) {
  int16_t minx = 0x7FFF, miny = 0x7FFF, maxx = -1, maxy = -1;
  *x1 = x;
  *y1 = y;
  *w = *h = 0;
  while (str && *str) {
    charBounds((unsigned char)(*str++), &x, &y, &minx, &miny, &maxx, &maxy);
  }
  if (maxx >= minx) {
    *x1 = minx;
    *w = (uint16_t)(maxx - minx + 1);
  }
  if (maxy >= miny) {
    *y1 = miny;
    *h = (uint16_t)(maxy - miny + 1);
  }
}

void Adafruit_GFX::getTextBounds(const __FlashStringHelper *str, int16_t x, int16_t y, int16_t *x1,
                                 int16_t *y1, uint16_t *w, uint16_t *h) {
  PGM_P p = reinterpret_cast<PGM_P>(str);
  int16_t minx = 0x7FFF, miny = 0x7FFF, maxx = -1, maxy = -1;
  *x1 = x;
  *y1 = y;
  *w = *h = 0;
  uint8_t c;
  while ((c = pgm_read_byte(p++)) != 0) {
    charBounds(c, &x, &y, &minx, &miny, &maxx, &maxy);
  }
  if (maxx >= minx) {
    *x1 = minx;
    *w = (uint16_t)(maxx - minx + 1);
  }
  if (maxy >= miny) {
    *y1 = miny;
    *h = (uint16_t)(maxy - miny + 1);
  }
}

void Adafruit_GFX::getTextBounds(const String &str, int16_t x, int16_t y, int16_t *x1, int16_t *y1,
                                 uint16_t *w, uint16_t *h) {
  getTextBounds(str.c_str(), x, y, x1, y1, w, h);
}

Adafruit_GFX_Button::Adafruit_GFX_Button()
    : _gfx(nullptr),
      _x1(0),
      _y1(0),
      _w(0),
      _h(0),
      _textsize_x(1),
      _textsize_y(1),
      _outlinecolor(0),
      _fillcolor(0),
      _textcolor(0),
      _label{0},
      currstate(false),
      laststate(false) {}

void Adafruit_GFX_Button::initButton(Adafruit_GFX *gfx, int16_t x, int16_t y, uint16_t w,
                                     uint16_t h, uint16_t outline, uint16_t fill,
                                     uint16_t textcolor, char *label, uint8_t textsize) {
  initButton(gfx, x, y, w, h, outline, fill, textcolor, label, textsize, textsize);
}

void Adafruit_GFX_Button::initButton(Adafruit_GFX *gfx, int16_t x, int16_t y, uint16_t w,
                                     uint16_t h, uint16_t outline, uint16_t fill,
                                     uint16_t textcolor, char *label, uint8_t textsize_x,
                                     uint8_t textsize_y) {
  initButtonUL(gfx, (int16_t)(x - w / 2), (int16_t)(y - h / 2), w, h, outline, fill, textcolor,
               label, textsize_x, textsize_y);
}

void Adafruit_GFX_Button::initButtonUL(Adafruit_GFX *gfx, int16_t x1, int16_t y1, uint16_t w,
                                       uint16_t h, uint16_t outline, uint16_t fill,
                                       uint16_t textcolor, char *label, uint8_t textsize) {
  initButtonUL(gfx, x1, y1, w, h, outline, fill, textcolor, label, textsize, textsize);
}

void Adafruit_GFX_Button::initButtonUL(Adafruit_GFX *gfx, int16_t x1, int16_t y1, uint16_t w,
                                       uint16_t h, uint16_t outline, uint16_t fill,
                                       uint16_t textcolor, char *label, uint8_t textsize_x,
                                       uint8_t textsize_y) {
  _x1 = x1;
  _y1 = y1;
  _w = w;
  _h = h;
  _outlinecolor = outline;
  _fillcolor = fill;
  _textcolor = textcolor;
  _textsize_x = textsize_x;
  _textsize_y = textsize_y;
  _gfx = gfx;
  strncpy(_label, label ? label : "", sizeof(_label) - 1);
  _label[sizeof(_label) - 1] = '\0';
}

void Adafruit_GFX_Button::drawButton(bool inverted) {
  if (!_gfx) return;
  uint16_t fill = inverted ? _textcolor : _fillcolor;
  uint16_t text = inverted ? _fillcolor : _textcolor;
  uint8_t r = (uint8_t)((_w < _h ? _w : _h) / 4);
  _gfx->fillRoundRect(_x1, _y1, (int16_t)_w, (int16_t)_h, r, fill);
  _gfx->drawRoundRect(_x1, _y1, (int16_t)_w, (int16_t)_h, r, _outlinecolor);
  _gfx->setCursor((int16_t)(_x1 + (_w / 2) - (strlen(_label) * 3 * _textsize_x)),
                  (int16_t)(_y1 + (_h / 2) - (4 * _textsize_y)));
  _gfx->setTextColor(text);
  _gfx->setTextSize(_textsize_x, _textsize_y);
  _gfx->print(_label);
}

bool Adafruit_GFX_Button::contains(int16_t x, int16_t y) const {
  return (x >= _x1) && (x < (int16_t)(_x1 + _w)) && (y >= _y1) && (y < (int16_t)(_y1 + _h));
}

GFXcanvas1::GFXcanvas1(uint16_t w, uint16_t h, bool allocate_buffer)
    : Adafruit_GFX((int16_t)w, (int16_t)h), buffer(nullptr), buffer_owned(allocate_buffer) {
  if (allocate_buffer) {
    size_t bytes = (size_t)((w + 7) / 8) * (size_t)h;
    buffer = (uint8_t *)malloc(bytes);
    if (buffer) memset(buffer, 0, bytes);
  }
}

GFXcanvas1::~GFXcanvas1() {
  if (buffer_owned && buffer) free(buffer);
}

void GFXcanvas1::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (!buffer || x < 0 || y < 0 || x >= _width || y >= _height) return;
  switch (rotation) {
    case 1: swap16(x, y); x = (int16_t)(WIDTH - x - 1); break;
    case 2: x = (int16_t)(WIDTH - x - 1); y = (int16_t)(HEIGHT - y - 1); break;
    case 3: swap16(x, y); y = (int16_t)(HEIGHT - y - 1); break;
    default: break;
  }
  uint8_t *ptr = &buffer[(x / 8) + y * ((WIDTH + 7) / 8)];
  uint8_t bit = (uint8_t)(0x80U >> (x & 7));
  if (color) *ptr |= bit;
  else *ptr &= (uint8_t)(~bit);
}

bool GFXcanvas1::getPixel(int16_t x, int16_t y) const {
  if (!buffer || x < 0 || y < 0 || x >= _width || y >= _height) return false;
  return (buffer[(x / 8) + y * ((WIDTH + 7) / 8)] & (0x80U >> (x & 7))) != 0;
}

void GFXcanvas1::fillScreen(uint16_t color) {
  if (buffer) memset(buffer, color ? 0xFF : 0x00, (size_t)((WIDTH + 7) / 8) * (size_t)HEIGHT);
}

GFXcanvas8::GFXcanvas8(uint16_t w, uint16_t h, bool allocate_buffer)
    : Adafruit_GFX((int16_t)w, (int16_t)h), buffer(nullptr), buffer_owned(allocate_buffer) {
  if (allocate_buffer) {
    size_t bytes = (size_t)w * (size_t)h;
    buffer = (uint8_t *)malloc(bytes);
    if (buffer) memset(buffer, 0, bytes);
  }
}

GFXcanvas8::~GFXcanvas8() {
  if (buffer_owned && buffer) free(buffer);
}

void GFXcanvas8::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (!buffer || x < 0 || y < 0 || x >= _width || y >= _height) return;
  switch (rotation) {
    case 1: swap16(x, y); x = (int16_t)(WIDTH - x - 1); break;
    case 2: x = (int16_t)(WIDTH - x - 1); y = (int16_t)(HEIGHT - y - 1); break;
    case 3: swap16(x, y); y = (int16_t)(HEIGHT - y - 1); break;
    default: break;
  }
  buffer[x + y * WIDTH] = (uint8_t)color;
}

uint8_t GFXcanvas8::getPixel(int16_t x, int16_t y) const {
  if (!buffer || x < 0 || y < 0 || x >= _width || y >= _height) return 0;
  return buffer[x + y * WIDTH];
}

void GFXcanvas8::fillScreen(uint16_t color) {
  if (buffer) memset(buffer, (uint8_t)color, (size_t)WIDTH * (size_t)HEIGHT);
}

GFXcanvas16::GFXcanvas16(uint16_t w, uint16_t h, bool allocate_buffer)
    : Adafruit_GFX((int16_t)w, (int16_t)h), buffer(nullptr), buffer_owned(allocate_buffer) {
  if (allocate_buffer) {
    size_t bytes = (size_t)w * (size_t)h * sizeof(uint16_t);
    buffer = (uint16_t *)malloc(bytes);
    if (buffer) memset(buffer, 0, bytes);
  }
}

GFXcanvas16::~GFXcanvas16() {
  if (buffer_owned && buffer) free(buffer);
}

void GFXcanvas16::drawPixel(int16_t x, int16_t y, uint16_t color) {
  if (!buffer || x < 0 || y < 0 || x >= _width || y >= _height) return;
  switch (rotation) {
    case 1: swap16(x, y); x = (int16_t)(WIDTH - x - 1); break;
    case 2: x = (int16_t)(WIDTH - x - 1); y = (int16_t)(HEIGHT - y - 1); break;
    case 3: swap16(x, y); y = (int16_t)(HEIGHT - y - 1); break;
    default: break;
  }
  buffer[x + y * WIDTH] = color;
}

uint16_t GFXcanvas16::getPixel(int16_t x, int16_t y) const {
  if (!buffer || x < 0 || y < 0 || x >= _width || y >= _height) return 0;
  return buffer[x + y * WIDTH];
}

void GFXcanvas16::fillScreen(uint16_t color) {
  if (!buffer) return;
  size_t count = (size_t)WIDTH * (size_t)HEIGHT;
  for (size_t i = 0; i < count; i++) buffer[i] = color;
}
