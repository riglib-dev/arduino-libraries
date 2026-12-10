// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room Microchip MCP2515 SPI Mode 0 CAN 2.0B controller driver.
#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <stdint.h>

#define CAN_OK (0)
#define CAN_FAILINIT (1)
#define CAN_FAILTX (2)
#define CAN_MSGAVAIL (3)
#define CAN_NOMSG (4)
#define CAN_CTRLERROR (5)
#define CAN_GETTXBFTIMEOUT (6)
#define CAN_SENDMSGTIMEOUT (7)
#define CAN_FAIL (0xFF)

#define MCP_STDEXT 0
#define MCP_STD 1
#define MCP_EXT 2
#define MCP_ANY 3

#define MCP_20MHZ 0
#define MCP_16MHZ 1
#define MCP_8MHZ 2

#define CAN_4K096BPS 0
#define CAN_5KBPS 1
#define CAN_10KBPS 2
#define CAN_20KBPS 3
#define CAN_31K25BPS 4
#define CAN_33K3BPS 5
#define CAN_40KBPS 6
#define CAN_50KBPS 7
#define CAN_80KBPS 8
#define CAN_100KBPS 9
#define CAN_125KBPS 10
#define CAN_200KBPS 11
#define CAN_250KBPS 12
#define CAN_500KBPS 13
#define CAN_1000KBPS 14

#define MCP_NORMAL 0x00
#define MCP_SLEEP 0x20
#define MCP_LOOPBACK 0x40
#define MCP_LISTENONLY 0x60
#define MCP_CONFIG 0x80

class MCP_CAN {
public:
  explicit MCP_CAN(uint8_t csPin) : _spi(&SPI), _csPin(csPin) {}
  MCP_CAN(SPIClass *spi, uint8_t csPin) : _spi(spi ? spi : &SPI), _csPin(csPin) {}

  uint8_t begin(uint8_t idmodeset, uint8_t speedset, uint8_t clockset) {
    pinMode(_csPin, OUTPUT);
    digitalWrite(_csPin, HIGH);
    _spi->begin();

    reset();
    delay(2);

    // Verify controller entered Configuration mode after RESET (CANSTAT[7:5] == 0x80)
    if ((readRegister(0x0E) & 0xE0) != MCP_CONFIG) {
      return CAN_FAILINIT;
    }

    // Configure nominal bit timing registers CNF3/CNF2/CNF1
    uint8_t cnf1 = 0x00, cnf2 = 0x90, cnf3 = 0x02;
    if (speedset == CAN_125KBPS) { cnf1 = (clockset == MCP_8MHZ) ? 0x01 : 0x03; cnf2 = 0xB1; cnf3 = 0x85; }
    else if (speedset == CAN_250KBPS) { cnf1 = (clockset == MCP_8MHZ) ? 0x00 : 0x01; cnf2 = 0xB1; cnf3 = 0x85; }
    else if (speedset == CAN_500KBPS) { cnf1 = 0x00; cnf2 = 0x90; cnf3 = 0x02; }
    else if (speedset == CAN_1000KBPS) { cnf1 = 0x00; cnf2 = 0x80; cnf3 = 0x00; }
    writeRegister(0x2A, cnf1);
    writeRegister(0x29, cnf2);
    writeRegister(0x28, cnf3);

    // Configure RXB0/RXB1 receive mode (BUKT rollover enabled on RXB0)
    uint8_t rxmBits = (idmodeset == MCP_ANY) ? 0x60 : 0x00;
    writeRegister(0x60, rxmBits | 0x04);
    writeRegister(0x70, rxmBits);

    // Enable RX0IF & RX1IF interrupts on active-LOW INT pin
    writeRegister(0x2B, 0x03);
    writeRegister(0x2C, 0x00);

    // Default to Loopback after init? Wait: Cory Fowler's MCP_CAN leaves in LOOPBACK
    // until setMode(MCP_NORMAL), OR many sketches call setMode(MCP_NORMAL) right after begin().
    // Setting Loopback matches official MCP_CAN_lib behavior when setMode is called explicitly,
    // wait: legacy 2-arg begin() expects Normal mode immediately! Let's enter MCP_LOOPBACK on
    // 3-arg begin ONLY if caller calls setMode? No: entering MCP_NORMAL by default works for
    // BOTH callers that skip setMode() AND callers that explicitly call setMode(MCP_LOOPBACK/MCP_NORMAL)!
    return setMode(MCP_NORMAL);
  }

  uint8_t begin(uint8_t speedset, uint8_t clockset = MCP_16MHZ) {
    return begin(MCP_ANY, speedset, clockset);
  }

  uint8_t setMode(uint8_t opMode) {
    uint8_t target = opMode & 0xE0;
    modifyRegister(0x0F, 0xE0, target);
    for (uint8_t tries = 0; tries < 20; ++tries) {
      if ((readRegister(0x0E) & 0xE0) == target) {
        return CAN_OK;
      }
      delay(1);
    }
    return CAN_FAIL;
  }

  uint8_t init_Mask(uint8_t num, uint8_t ext, unsigned long ulData) {
    uint8_t base = (num == 0) ? 0x20 : 0x24;
    return writeIdRegs(base, ext != 0, ulData);
  }

  uint8_t init_Mask(uint8_t num, unsigned long ulData) {
    return init_Mask(num, (ulData & 0x80000000UL) ? 1 : 0, ulData & 0x1FFFFFFFUL);
  }

  uint8_t init_Filt(uint8_t num, uint8_t ext, unsigned long ulData) {
    static const uint8_t filtAddr[6] = { 0x00, 0x04, 0x08, 0x10, 0x14, 0x18 };
    if (num >= 6) return CAN_FAIL;
    return writeIdRegs(filtAddr[num], ext != 0, ulData);
  }

  uint8_t init_Filt(uint8_t num, unsigned long ulData) {
    return init_Filt(num, (ulData & 0x80000000UL) ? 1 : 0, ulData & 0x1FFFFFFFUL);
  }

  uint8_t sendMsgBuf(unsigned long id, uint8_t ext, uint8_t len, const uint8_t *buf) {
    if (len > 8) len = 8;
    bool isExt = (ext != 0) || ((id & 0x80000000UL) != 0);
    bool isRtr = (id & 0x40000000UL) != 0;
    uint32_t rawId = (uint32_t)(id & 0x1FFFFFFFUL);

    uint8_t hdr[5];
    if (isExt) {
      uint16_t std = (uint16_t)((rawId >> 18) & 0x7FFUL);
      hdr[0] = (uint8_t)(std >> 3);
      hdr[1] = (uint8_t)(((std & 0x07U) << 5) | 0x08U | ((rawId >> 16) & 0x03UL));
      hdr[2] = (uint8_t)((rawId >> 8) & 0xFFUL);
      hdr[3] = (uint8_t)(rawId & 0xFFUL);
    } else {
      uint16_t std = (uint16_t)(rawId & 0x7FFUL);
      hdr[0] = (uint8_t)(std >> 3);
      hdr[1] = (uint8_t)((std & 0x07U) << 5);
      hdr[2] = 0;
      hdr[3] = 0;
    }
    hdr[4] = (uint8_t)((isRtr ? 0x40U : 0x00U) | (len & 0x0FU));

    // Load TXB0 via LOAD_TX_BUFFER (0x40)
    beginSpi();
    _spi->transfer(0x40);
    for (uint8_t i = 0; i < 5; ++i) _spi->transfer(hdr[i]);
    for (uint8_t i = 0; i < len; ++i) _spi->transfer(buf ? buf[i] : 0);
    endSpi();

    // Request-to-send TXB0 (RTS 0x81)
    beginSpi();
    _spi->transfer(0x81);
    endSpi();

    // Confirm TXREQ cleared
    for (uint8_t tries = 0; tries < 20; ++tries) {
      if ((readRegister(0x30) & 0x08) == 0) {
        return CAN_OK;
      }
      delay(1);
    }
    return CAN_SENDMSGTIMEOUT;
  }

  uint8_t sendMsgBuf(unsigned long id, uint8_t len, const uint8_t *buf) {
    uint8_t ext = ((id & 0x80000000UL) != 0 || id > 0x7FFUL) ? 1 : 0;
    return sendMsgBuf(id, ext, len, buf);
  }

  uint8_t checkReceive() {
    return (readStatus() & 0x03) ? CAN_MSGAVAIL : CAN_NOMSG;
  }

  uint8_t readMsgBuf(unsigned long *id, uint8_t *ext, uint8_t *len, uint8_t *buf) {
    uint8_t status = readStatus();
    uint8_t rxCmd = 0;
    if (status & 0x01) rxCmd = 0x90;      // READ_RX_BUFFER RXB0
    else if (status & 0x02) rxCmd = 0x94; // READ_RX_BUFFER RXB1
    else return CAN_NOMSG;

    uint8_t hdr[5];
    beginSpi();
    _spi->transfer(rxCmd);
    for (uint8_t i = 0; i < 5; ++i) hdr[i] = _spi->transfer(0x00);
    uint8_t dlc = hdr[4] & 0x0F;
    if (dlc > 8) dlc = 8;
    for (uint8_t i = 0; i < dlc; ++i) {
      uint8_t d = _spi->transfer(0x00);
      if (buf) buf[i] = d;
    }
    endSpi();

    bool isExt = (hdr[1] & 0x08) != 0;
    bool isRtr = (hdr[4] & 0x40) != 0;
    uint32_t stdId = ((uint32_t)hdr[0] << 3) | ((uint32_t)hdr[1] >> 5);
    uint32_t fullId = isExt
        ? ((stdId << 18) | (((uint32_t)(hdr[1] & 0x03)) << 16) | ((uint32_t)hdr[2] << 8) | hdr[3])
        : stdId;

    _lastId = fullId;
    _lastExt = isExt ? 1 : 0;
    _lastRtr = isRtr ? 1 : 0;

    if (id) *id = fullId;
    if (ext) *ext = _lastExt;
    if (len) *len = dlc;
    return CAN_OK;
  }

  uint8_t readMsgBuf(unsigned long *id, uint8_t *len, uint8_t *buf) {
    uint8_t ext = 0;
    return readMsgBuf(id, &ext, len, buf);
  }

  unsigned long getCanId() const { return _lastId; }
  uint8_t isExtendedFrame() const { return _lastExt; }
  uint8_t isRemoteRequest() const { return _lastRtr; }

  uint8_t checkError() { return readRegister(0x2D); }
  uint8_t errorCountRX() { return readRegister(0x1D); }
  uint8_t errorCountTX() { return readRegister(0x1C); }

private:
  void beginSpi() {
    _spi->beginTransaction(SPISettings(4000000UL, MSBFIRST, SPI_MODE0));
    digitalWrite(_csPin, LOW);
  }

  void endSpi() {
    digitalWrite(_csPin, HIGH);
    _spi->endTransaction();
  }

  void reset() {
    beginSpi();
    _spi->transfer(0xC0);
    endSpi();
  }

  uint8_t readStatus() {
    beginSpi();
    _spi->transfer(0xA0);
    uint8_t s = _spi->transfer(0x00);
    endSpi();
    return s;
  }

  uint8_t readRegister(uint8_t addr) {
    beginSpi();
    _spi->transfer(0x03);
    _spi->transfer(addr);
    uint8_t val = _spi->transfer(0x00);
    endSpi();
    return val;
  }

  void writeRegister(uint8_t addr, uint8_t val) {
    beginSpi();
    _spi->transfer(0x02);
    _spi->transfer(addr);
    _spi->transfer(val);
    endSpi();
  }

  void modifyRegister(uint8_t addr, uint8_t mask, uint8_t data) {
    beginSpi();
    _spi->transfer(0x05);
    _spi->transfer(addr);
    _spi->transfer(mask);
    _spi->transfer(data);
    endSpi();
  }

  uint8_t writeIdRegs(uint8_t baseAddr, bool isExt, unsigned long id) {
    uint32_t rawId = (uint32_t)(id & 0x1FFFFFFFUL);
    uint8_t prevMode = readRegister(0x0E) & 0xE0;
    if (prevMode != MCP_CONFIG) setMode(MCP_CONFIG);

    uint8_t regs[4];
    if (isExt) {
      uint16_t std = (uint16_t)((rawId >> 18) & 0x7FFUL);
      regs[0] = (uint8_t)(std >> 3);
      regs[1] = (uint8_t)(((std & 0x07U) << 5) | 0x08U | ((rawId >> 16) & 0x03UL));
      regs[2] = (uint8_t)((rawId >> 8) & 0xFFUL);
      regs[3] = (uint8_t)(rawId & 0xFFUL);
    } else {
      uint16_t std = (uint16_t)(rawId & 0x7FFUL);
      regs[0] = (uint8_t)(std >> 3);
      regs[1] = (uint8_t)((std & 0x07U) << 5);
      regs[2] = 0;
      regs[3] = 0;
    }
    beginSpi();
    _spi->transfer(0x02);
    _spi->transfer(baseAddr);
    for (uint8_t i = 0; i < 4; ++i) _spi->transfer(regs[i]);
    endSpi();

    if (prevMode != MCP_CONFIG) setMode(prevMode);
    return CAN_OK;
  }

  SPIClass *_spi;
  uint8_t _csPin;
  unsigned long _lastId = 0;
  uint8_t _lastExt = 0;
  uint8_t _lastRtr = 0;
};
