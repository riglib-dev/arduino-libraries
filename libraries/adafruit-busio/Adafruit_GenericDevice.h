// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

typedef bool (*busio_genericdevice_read_t)(void *obj, uint8_t *buffer, size_t len);
typedef bool (*busio_genericdevice_write_t)(void *obj, const uint8_t *buffer, size_t len);
typedef bool (*busio_genericdevice_readreg_t)(void *obj, uint8_t *addr_buf, uint8_t addrsiz,
                                              uint8_t *data, uint16_t datalen);
typedef bool (*busio_genericdevice_writereg_t)(void *obj, uint8_t *addr_buf, uint8_t addrsiz,
                                               const uint8_t *data, uint16_t datalen);

class Adafruit_GenericDevice {
public:
  Adafruit_GenericDevice(void *obj, busio_genericdevice_read_t read_func,
                         busio_genericdevice_write_t write_func,
                         busio_genericdevice_readreg_t readreg_func = nullptr,
                         busio_genericdevice_writereg_t writereg_func = nullptr);
  bool begin();
  bool read(uint8_t *buffer, size_t len);
  bool write(const uint8_t *buffer, size_t len);
  bool readRegister(uint8_t *addr_buf, uint8_t addrsiz, uint8_t *buf, uint16_t bufsiz);
  bool writeRegister(uint8_t *addr_buf, uint8_t addrsiz, const uint8_t *buf, uint16_t bufsiz);

protected:
  void *_obj;
  busio_genericdevice_read_t _read_func;
  busio_genericdevice_write_t _write_func;
  busio_genericdevice_readreg_t _readreg_func;
  busio_genericdevice_writereg_t _writereg_func;
  bool _begun;
};
