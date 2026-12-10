// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_MCP23XXX.h"

Adafruit_MCP23XXX::Adafruit_MCP23XXX()
    : i2c_dev(nullptr), spi_dev(nullptr), pinCount(0), hw_addr(0) {}

Adafruit_MCP23XXX::~Adafruit_MCP23XXX() {
  if (i2c_dev) {
    delete i2c_dev;
    i2c_dev = nullptr;
  }
  if (spi_dev) {
    delete spi_dev;
    spi_dev = nullptr;
  }
}

uint16_t Adafruit_MCP23XXX::getRegisterAddr(uint8_t baseAddress, uint8_t port) const {
  uint16_t reg = (pinCount > 8) ? (uint16_t)((baseAddress << 1) | (port & 0x01U)) : baseAddress;
  if (spi_dev) {
    uint8_t opcode = (uint8_t)(0x40U | ((hw_addr & 0x07U) << 1));
    return (uint16_t)(((uint16_t)opcode << 8) | reg);
  }
  return reg;
}

bool Adafruit_MCP23XXX::writeReg(uint8_t baseAddress, uint8_t port, uint8_t value) {
  uint16_t addr = getRegisterAddr(baseAddress, port);
  Adafruit_BusIO_Register reg(i2c_dev, spi_dev, ADDRESSED_OPCODE_BIT0_LOW_TOWRITE, addr, 1);
  return reg.write(value);
}

uint8_t Adafruit_MCP23XXX::readReg(uint8_t baseAddress, uint8_t port) {
  uint16_t addr = getRegisterAddr(baseAddress, port);
  Adafruit_BusIO_Register reg(i2c_dev, spi_dev, ADDRESSED_OPCODE_BIT0_LOW_TOWRITE, addr, 1);
  uint8_t val = 0;
  if (!reg.read(&val)) return 0;
  return val;
}

bool Adafruit_MCP23XXX::begin_I2C(uint8_t i2c_addr, TwoWire *wire) {
  if (spi_dev) {
    delete spi_dev;
    spi_dev = nullptr;
  }
  if (i2c_dev) {
    delete i2c_dev;
    i2c_dev = nullptr;
  }
  i2c_dev = new Adafruit_I2CDevice(i2c_addr, wire);
  if (!i2c_dev) return false;
  return i2c_dev->begin();
}

bool Adafruit_MCP23XXX::begin_SPI(uint8_t cs_pin, SPIClass *theSPI, uint8_t _hw_addr) {
  if (i2c_dev) {
    delete i2c_dev;
    i2c_dev = nullptr;
  }
  if (spi_dev) {
    delete spi_dev;
    spi_dev = nullptr;
  }
  hw_addr = _hw_addr & 0x07U;
  spi_dev = new Adafruit_SPIDevice((int8_t)cs_pin, 1000000, SPI_BITORDER_MSBFIRST, SPI_MODE0, theSPI);
  if (!spi_dev || !spi_dev->begin()) return false;
  // Enable HAEN (bit 3) so hardware address pins A2..A0 are honored in SPI mode
  uint8_t iocon = readReg(MCP23XXX_IOCON, 0);
  writeReg(MCP23XXX_IOCON, 0, (uint8_t)(iocon | 0x08U));
  return true;
}

bool Adafruit_MCP23XXX::begin_SPI(int8_t cs_pin, int8_t sck_pin, int8_t miso_pin,
                                  int8_t mosi_pin, uint8_t _hw_addr) {
  if (i2c_dev) {
    delete i2c_dev;
    i2c_dev = nullptr;
  }
  if (spi_dev) {
    delete spi_dev;
    spi_dev = nullptr;
  }
  hw_addr = _hw_addr & 0x07U;
  spi_dev = new Adafruit_SPIDevice(cs_pin, sck_pin, miso_pin, mosi_pin, 1000000,
                                   SPI_BITORDER_MSBFIRST, SPI_MODE0);
  if (!spi_dev || !spi_dev->begin()) return false;
  uint8_t iocon = readReg(MCP23XXX_IOCON, 0);
  writeReg(MCP23XXX_IOCON, 0, (uint8_t)(iocon | 0x08U));
  return true;
}

void Adafruit_MCP23XXX::pinMode(uint8_t pin, uint8_t mode) {
  if (pin >= pinCount) return;
  uint8_t port = (uint8_t)(pin >> 3);
  uint8_t bitMask = (uint8_t)(1U << (pin & 0x07U));

  uint8_t iodir = readReg(MCP23XXX_IODIR, port);
  uint8_t gppu = readReg(MCP23XXX_GPPU, port);

  if (mode == OUTPUT) {
    iodir &= (uint8_t)(~bitMask);
    gppu &= (uint8_t)(~bitMask);
  } else {
    iodir |= bitMask;
    if (mode == INPUT_PULLUP) {
      gppu |= bitMask;
    } else {
      gppu &= (uint8_t)(~bitMask);
    }
  }
  writeReg(MCP23XXX_IODIR, port, iodir);
  writeReg(MCP23XXX_GPPU, port, gppu);
}

uint8_t Adafruit_MCP23XXX::digitalRead(uint8_t pin) {
  if (pin >= pinCount) return LOW;
  uint8_t port = (uint8_t)(pin >> 3);
  uint8_t bitMask = (uint8_t)(1U << (pin & 0x07U));
  return (readReg(MCP23XXX_GPIO, port) & bitMask) ? HIGH : LOW;
}

void Adafruit_MCP23XXX::digitalWrite(uint8_t pin, uint8_t value) {
  if (pin >= pinCount) return;
  uint8_t port = (uint8_t)(pin >> 3);
  uint8_t bitMask = (uint8_t)(1U << (pin & 0x07U));
  uint8_t olat = readReg(MCP23XXX_OLAT, port);
  if (value == LOW) {
    olat &= (uint8_t)(~bitMask);
  } else {
    olat |= bitMask;
  }
  writeReg(MCP23XXX_GPIO, port, olat);
}

void Adafruit_MCP23XXX::setupInterrupts(bool mirroring, bool openDrain, uint8_t polarity) {
  uint8_t iocon = readReg(MCP23XXX_IOCON, 0);
  if (mirroring) iocon |= 0x40U;
  else iocon &= (uint8_t)(~0x40U);
  if (openDrain) iocon |= 0x04U;
  else iocon &= (uint8_t)(~0x04U);
  if (polarity == HIGH) iocon |= 0x02U;
  else iocon &= (uint8_t)(~0x02U);
  writeReg(MCP23XXX_IOCON, 0, iocon);
}

void Adafruit_MCP23XXX::setupInterruptPin(uint8_t pin, uint8_t mode) {
  if (pin >= pinCount) return;
  uint8_t port = (uint8_t)(pin >> 3);
  uint8_t bitMask = (uint8_t)(1U << (pin & 0x07U));

  uint8_t intcon = readReg(MCP23XXX_INTCON, port);
  uint8_t defval = readReg(MCP23XXX_DEFVAL, port);
  if (mode == CHANGE) {
    intcon &= (uint8_t)(~bitMask);
  } else {
    intcon |= bitMask;
    if (mode == LOW) defval |= bitMask;
    else defval &= (uint8_t)(~bitMask);
  }
  writeReg(MCP23XXX_DEFVAL, port, defval);
  writeReg(MCP23XXX_INTCON, port, intcon);

  uint8_t gpinten = readReg(MCP23XXX_GPINTEN, port);
  gpinten |= bitMask;
  writeReg(MCP23XXX_GPINTEN, port, gpinten);
}

void Adafruit_MCP23XXX::disableInterruptPin(uint8_t pin) {
  if (pin >= pinCount) return;
  uint8_t port = (uint8_t)(pin >> 3);
  uint8_t bitMask = (uint8_t)(1U << (pin & 0x07U));
  uint8_t gpinten = readReg(MCP23XXX_GPINTEN, port);
  gpinten &= (uint8_t)(~bitMask);
  writeReg(MCP23XXX_GPINTEN, port, gpinten);
}

void Adafruit_MCP23XXX::clearInterrupts() {
  (void)getCapturedInterrupt();
}

uint8_t Adafruit_MCP23XXX::getLastInterruptPin() {
  uint8_t ports = (pinCount > 8) ? 2 : 1;
  for (uint8_t port = 0; port < ports; port++) {
    uint8_t intf = readReg(MCP23XXX_INTF, port);
    for (uint8_t bit = 0; bit < 8; bit++) {
      if (intf & (1U << bit)) return (uint8_t)(port * 8U + bit);
    }
  }
  return MCP23XXX_INT_ERR;
}

uint16_t Adafruit_MCP23XXX::getCapturedInterrupt() {
  uint16_t result = readReg(MCP23XXX_INTCAP, 0);
  if (pinCount > 8) {
    result |= (uint16_t)readReg(MCP23XXX_INTCAP, 1) << 8;
  }
  return result;
}
