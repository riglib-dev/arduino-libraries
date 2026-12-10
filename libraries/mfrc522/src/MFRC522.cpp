// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "MFRC522.h"

namespace {
static SPISettings mfrc522SpiSettings() {
  return SPISettings(MFRC522_SPICLOCK, MSBFIRST, SPI_MODE0);
}
} // namespace

MFRC522::MFRC522() : uid{0, {0}, 0}, _chipSelectPin(SS), _resetPowerDownPin(UNUSED_PIN) {}

MFRC522::MFRC522(byte resetPowerDownPin)
    : uid{0, {0}, 0}, _chipSelectPin(SS), _resetPowerDownPin(resetPowerDownPin) {}

MFRC522::MFRC522(byte chipSelectPin, byte resetPowerDownPin)
    : uid{0, {0}, 0}, _chipSelectPin(chipSelectPin), _resetPowerDownPin(resetPowerDownPin) {}

void MFRC522::PCD_WriteRegister(PCD_Register reg, byte value) {
  SPI.beginTransaction(mfrc522SpiSettings());
  digitalWrite(_chipSelectPin, LOW);
  SPI.transfer((byte)(reg & 0x7EU));
  SPI.transfer(value);
  digitalWrite(_chipSelectPin, HIGH);
  SPI.endTransaction();
}

void MFRC522::PCD_WriteRegister(PCD_Register reg, byte count, byte *values) {
  SPI.beginTransaction(mfrc522SpiSettings());
  digitalWrite(_chipSelectPin, LOW);
  SPI.transfer((byte)(reg & 0x7EU));
  for (byte i = 0; i < count; i++) {
    SPI.transfer(values[i]);
  }
  digitalWrite(_chipSelectPin, HIGH);
  SPI.endTransaction();
}

byte MFRC522::PCD_ReadRegister(PCD_Register reg) {
  SPI.beginTransaction(mfrc522SpiSettings());
  digitalWrite(_chipSelectPin, LOW);
  SPI.transfer((byte)(0x80U | (reg & 0x7EU)));
  byte value = SPI.transfer(0);
  digitalWrite(_chipSelectPin, HIGH);
  SPI.endTransaction();
  return value;
}

void MFRC522::PCD_ReadRegister(PCD_Register reg, byte count, byte *values, byte rxAlign) {
  if (count == 0) return;
  byte address = (byte)(0x80U | (reg & 0x7EU));
  SPI.beginTransaction(mfrc522SpiSettings());
  digitalWrite(_chipSelectPin, LOW);
  SPI.transfer(address);
  for (byte i = 0; i < count; i++) {
    byte nextAddr = (i + 1 < count) ? address : 0;
    byte val = SPI.transfer(nextAddr);
    if (i == 0 && rxAlign > 0) {
      byte mask = (byte)((0xFFU << rxAlign) & 0xFFU);
      values[0] = (byte)((values[0] & (byte)(~mask)) | (val & mask));
    } else {
      values[i] = val;
    }
  }
  digitalWrite(_chipSelectPin, HIGH);
  SPI.endTransaction();
}

void MFRC522::PCD_SetRegisterBitMask(PCD_Register reg, byte mask) {
  byte tmp = PCD_ReadRegister(reg);
  PCD_WriteRegister(reg, (byte)(tmp | mask));
}

void MFRC522::PCD_ClearRegisterBitMask(PCD_Register reg, byte mask) {
  byte tmp = PCD_ReadRegister(reg);
  PCD_WriteRegister(reg, (byte)(tmp & (byte)(~mask)));
}

MFRC522::StatusCode MFRC522::PCD_CalculateCRC(byte *data, byte length, byte *result) {
  PCD_WriteRegister(CommandReg, PCD_Idle);
  PCD_WriteRegister(DivIrqReg, 0x04); // Clear CRCIRq
  PCD_WriteRegister(FIFOLevelReg, 0x80); // Flush FIFO
  PCD_WriteRegister(FIFODataReg, length, data);
  PCD_WriteRegister(CommandReg, PCD_CalcCRC);

  uint32_t deadline = millis() + 89UL;
  do {
    byte n = PCD_ReadRegister(DivIrqReg);
    if (n & 0x04U) {
      PCD_WriteRegister(CommandReg, PCD_Idle);
      result[0] = PCD_ReadRegister(CRCResultRegL);
      result[1] = PCD_ReadRegister(CRCResultRegH);
      return STATUS_OK;
    }
  } while ((int32_t)(millis() - deadline) < 0);

  return STATUS_TIMEOUT;
}

void MFRC522::PCD_Init() {
  bool hardReset = false;
  pinMode(_chipSelectPin, OUTPUT);
  digitalWrite(_chipSelectPin, HIGH);

  if (_resetPowerDownPin != UNUSED_PIN) {
    pinMode(_resetPowerDownPin, INPUT);
    if (digitalRead(_resetPowerDownPin) == LOW) {
      pinMode(_resetPowerDownPin, OUTPUT);
      digitalWrite(_resetPowerDownPin, LOW);
      delayMicroseconds(2);
      digitalWrite(_resetPowerDownPin, HIGH);
      delay(50);
      hardReset = true;
    } else {
      pinMode(_resetPowerDownPin, OUTPUT);
      digitalWrite(_resetPowerDownPin, HIGH);
    }
  }

  if (!hardReset) {
    PCD_Reset();
  }

  // Standard 106 kbps ISO14443A baseline (NXP MFRC522 Rev 3.9)
  PCD_WriteRegister(TxModeReg, 0x00);
  PCD_WriteRegister(RxModeReg, 0x00);
  PCD_WriteRegister(ModWidthReg, 0x26);

  // Internal timer: TAuto=1, f_timer = 13.56 MHz / (2*169 + 1) = 40 kHz, reload 1000 => 25 ms
  PCD_WriteRegister(TModeReg, 0x80);
  PCD_WriteRegister(TPrescalerReg, 0xA9);
  PCD_WriteRegister(TReloadRegH, 0x03);
  PCD_WriteRegister(TReloadRegL, 0xE8);

  PCD_WriteRegister(TxASKReg, 0x40); // Force 100% ASK modulation
  PCD_WriteRegister(ModeReg, 0x3D);  // CRC initial value 0x6363 (ISO 14443A)
  PCD_AntennaOn();
}

void MFRC522::PCD_Init(byte resetPowerDownPin) {
  PCD_Init(_chipSelectPin, resetPowerDownPin);
}

void MFRC522::PCD_Init(byte chipSelectPin, byte resetPowerDownPin) {
  _chipSelectPin = chipSelectPin;
  _resetPowerDownPin = resetPowerDownPin;
  PCD_Init();
}

void MFRC522::PCD_Reset() {
  PCD_WriteRegister(CommandReg, PCD_SoftReset);
  uint8_t count = 0;
  do {
    delay(50);
  } while ((PCD_ReadRegister(CommandReg) & (1U << 4)) && (++count) < 3);
}

void MFRC522::PCD_AntennaOn() {
  byte value = PCD_ReadRegister(TxControlReg);
  if ((value & 0x03U) != 0x03U) {
    PCD_WriteRegister(TxControlReg, (byte)(value | 0x03U));
  }
}

void MFRC522::PCD_AntennaOff() {
  PCD_ClearRegisterBitMask(TxControlReg, 0x03);
}

byte MFRC522::PCD_GetAntennaGain() {
  return (byte)(PCD_ReadRegister(RFCfgReg) & (0x07U << 4));
}

void MFRC522::PCD_SetAntennaGain(byte mask) {
  if (PCD_GetAntennaGain() != mask) {
    PCD_ClearRegisterBitMask(RFCfgReg, (byte)(0x07U << 4));
    PCD_SetRegisterBitMask(RFCfgReg, (byte)(mask & (0x07U << 4)));
  }
}

bool MFRC522::PCD_PerformSelfTest() {
  byte ver = PCD_ReadRegister(VersionReg);
  return ver == 0x91 || ver == 0x92 || ver == 0x88;
}

void MFRC522::PCD_SoftPowerDown() {
  byte val = PCD_ReadRegister(CommandReg);
  PCD_WriteRegister(CommandReg, (byte)(val | (1U << 4)));
}

void MFRC522::PCD_SoftPowerUp() {
  byte val = PCD_ReadRegister(CommandReg);
  PCD_WriteRegister(CommandReg, (byte)(val & (byte)(~(1U << 4))));
  uint32_t deadline = millis() + 500UL;
  while ((int32_t)(millis() - deadline) < 0) {
    if ((PCD_ReadRegister(CommandReg) & (1U << 4)) == 0) break;
  }
}

MFRC522::StatusCode MFRC522::PCD_TransceiveData(byte *sendData, byte sendLen, byte *backData,
                                                byte *backLen, byte *validBits, byte rxAlign,
                                                bool checkCRC) {
  return PCD_CommunicateWithPICC(PCD_Transceive, 0x30, sendData, sendLen, backData, backLen,
                                 validBits, rxAlign, checkCRC);
}

MFRC522::StatusCode MFRC522::PCD_CommunicateWithPICC(byte command, byte waitIRq, byte *sendData,
                                                     byte sendLen, byte *backData, byte *backLen,
                                                     byte *validBits, byte rxAlign, bool checkCRC) {
  byte txLastBits = validBits ? (byte)(*validBits & 0x07U) : 0;
  byte bitFraming = (byte)((rxAlign << 4) | txLastBits);

  PCD_WriteRegister(CommandReg, PCD_Idle);
  PCD_WriteRegister(ComIrqReg, 0x7F);
  PCD_WriteRegister(FIFOLevelReg, 0x80);
  PCD_WriteRegister(FIFODataReg, sendLen, sendData);
  PCD_WriteRegister(BitFramingReg, bitFraming);
  PCD_WriteRegister(CommandReg, command);
  if (command == PCD_Transceive) {
    PCD_SetRegisterBitMask(BitFramingReg, 0x80); // StartSend
  }

  uint32_t deadline = millis() + 36UL;
  bool completed = false;
  do {
    byte n = PCD_ReadRegister(ComIrqReg);
    if (n & waitIRq) {
      completed = true;
      break;
    }
    if (n & 0x01U) {
      return STATUS_TIMEOUT;
    }
  } while ((int32_t)(millis() - deadline) < 0);

  if (!completed) return STATUS_TIMEOUT;

  byte errorReg = PCD_ReadRegister(ErrorReg);
  if (errorReg & 0x13U) {
    return STATUS_ERROR;
  }

  byte _validBits = 0;
  if (backData && backLen) {
    byte n = PCD_ReadRegister(FIFOLevelReg);
    if (n > *backLen) return STATUS_NO_ROOM;
    *backLen = n;
    PCD_ReadRegister(FIFODataReg, n, backData, rxAlign);
    _validBits = (byte)(PCD_ReadRegister(ControlReg) & 0x07U);
    if (validBits) *validBits = _validBits;
  }

  if (errorReg & 0x08U) {
    return STATUS_COLLISION;
  }

  if (backData && backLen && checkCRC) {
    if (*backLen == 1 && _validBits == 4) return STATUS_MIFARE_NACK;
    if (*backLen < 2 || _validBits != 0) return STATUS_CRC_WRONG;
    byte crcBuf[2];
    StatusCode crcStatus = PCD_CalculateCRC(backData, (byte)(*backLen - 2), crcBuf);
    if (crcStatus != STATUS_OK) return crcStatus;
    if (backData[*backLen - 2] != crcBuf[0] || backData[*backLen - 1] != crcBuf[1]) {
      return STATUS_CRC_WRONG;
    }
  }
  return STATUS_OK;
}

MFRC522::StatusCode MFRC522::PICC_RequestA(byte *bufferATQA, byte *bufferSize) {
  return PICC_REQA_or_WUPA(PICC_CMD_REQA, bufferATQA, bufferSize);
}

MFRC522::StatusCode MFRC522::PICC_WakeupA(byte *bufferATQA, byte *bufferSize) {
  return PICC_REQA_or_WUPA(PICC_CMD_WUPA, bufferATQA, bufferSize);
}

MFRC522::StatusCode MFRC522::PICC_REQA_or_WUPA(byte command, byte *bufferATQA, byte *bufferSize) {
  if (!bufferATQA || !bufferSize || *bufferSize < 2) return STATUS_NO_ROOM;
  PCD_ClearRegisterBitMask(CollReg, 0x80);
  byte validBits = 7;
  StatusCode status = PCD_TransceiveData(&command, 1, bufferATQA, bufferSize, &validBits);
  if (status != STATUS_OK) return status;
  if (*bufferSize != 2 || validBits != 0) return STATUS_ERROR;
  return STATUS_OK;
}

MFRC522::StatusCode MFRC522::PICC_Select(Uid *uidPtr, byte /*validBits*/) {
  if (!uidPtr) return STATUS_INVALID;
  PCD_ClearRegisterBitMask(CollReg, 0x80);

  const byte cascadeCmds[3] = {PICC_CMD_SEL_CL1, PICC_CMD_SEL_CL2, PICC_CMD_SEL_CL3};
  byte uidOutIdx = 0;

  for (byte level = 0; level < 3; level++) {
    // Anticollision frame: [SEL_CLx, NVB=0x20] -> expects 5 bytes (4 UID/CT + 1 BCC)
    byte antiReq[2] = {cascadeCmds[level], 0x20};
    byte antiResp[5] = {0};
    byte respLen = sizeof(antiResp);
    byte txBits = 0;
    StatusCode st = PCD_TransceiveData(antiReq, 2, antiResp, &respLen, &txBits);
    if (st != STATUS_OK) return st;
    if (respLen != 5 || txBits != 0) return STATUS_ERROR;

    byte bcc = (byte)(antiResp[0] ^ antiResp[1] ^ antiResp[2] ^ antiResp[3]);
    if (bcc != antiResp[4]) return STATUS_ERROR;

    // Select frame: [SEL_CLx, NVB=0x70, b0..b3, BCC, CRC_L, CRC_H] -> expects 3 bytes (SAK + CRC)
    byte selReq[9];
    selReq[0] = cascadeCmds[level];
    selReq[1] = 0x70;
    for (byte i = 0; i < 5; i++) selReq[2 + i] = antiResp[i];
    st = PCD_CalculateCRC(selReq, 7, &selReq[7]);
    if (st != STATUS_OK) return st;

    byte sakResp[3] = {0};
    byte sakLen = sizeof(sakResp);
    txBits = 0;
    st = PCD_TransceiveData(selReq, 9, sakResp, &sakLen, &txBits, 0, true);
    if (st != STATUS_OK) return st;
    if (sakLen != 3 || txBits != 0) return STATUS_ERROR;

    bool cascadeContinue = (antiResp[0] == PICC_CMD_CT) || ((sakResp[0] & 0x04U) != 0);
    if (antiResp[0] == PICC_CMD_CT) {
      for (byte i = 1; i < 4 && uidOutIdx < 10; i++) {
        uidPtr->uidByte[uidOutIdx++] = antiResp[i];
      }
    } else {
      for (byte i = 0; i < 4 && uidOutIdx < 10; i++) {
        uidPtr->uidByte[uidOutIdx++] = antiResp[i];
      }
    }

    uidPtr->sak = sakResp[0];
    if (!cascadeContinue) {
      uidPtr->size = uidOutIdx;
      return STATUS_OK;
    }
  }
  return STATUS_ERROR;
}

MFRC522::StatusCode MFRC522::PICC_HaltA() {
  byte buffer[4];
  buffer[0] = PICC_CMD_HLTA;
  buffer[1] = 0x00;
  StatusCode result = PCD_CalculateCRC(buffer, 2, &buffer[2]);
  if (result != STATUS_OK) return result;
  result = PCD_TransceiveData(buffer, sizeof(buffer), nullptr, nullptr);
  if (result == STATUS_TIMEOUT) return STATUS_OK;
  if (result == STATUS_OK) return STATUS_ERROR;
  return result;
}

MFRC522::StatusCode MFRC522::PCD_Authenticate(byte command, byte blockAddr, MIFARE_Key *key,
                                              Uid *uidPtr) {
  if (!key || !uidPtr) return STATUS_INVALID;
  byte sendData[12];
  sendData[0] = command;
  sendData[1] = blockAddr;
  for (byte i = 0; i < MF_KEY_SIZE; i++) sendData[2 + i] = key->keyByte[i];
  byte uidStart = (uidPtr->size > 4) ? (byte)(uidPtr->size - 4) : 0;
  for (byte i = 0; i < 4; i++) sendData[8 + i] = uidPtr->uidByte[uidStart + i];
  return PCD_CommunicateWithPICC(PCD_MFAuthent, 0x10, sendData, sizeof(sendData));
}

void MFRC522::PCD_StopCrypto1() {
  PCD_ClearRegisterBitMask(Status2Reg, 0x08);
}

MFRC522::StatusCode MFRC522::MIFARE_Read(byte blockAddr, byte *buffer, byte *bufferSize) {
  if (!buffer || !bufferSize || *bufferSize < 18) return STATUS_NO_ROOM;
  byte cmd[4] = {PICC_CMD_MF_READ, blockAddr, 0, 0};
  StatusCode st = PCD_CalculateCRC(cmd, 2, &cmd[2]);
  if (st != STATUS_OK) return st;
  return PCD_TransceiveData(cmd, 4, buffer, bufferSize, nullptr, 0, true);
}

MFRC522::StatusCode MFRC522::MIFARE_Write(byte blockAddr, byte *buffer, byte bufferSize) {
  if (!buffer || bufferSize < 16) return STATUS_INVALID;
  byte cmd[2] = {PICC_CMD_MF_WRITE, blockAddr};
  StatusCode st = PCD_MIFARE_Transceive(cmd, 2);
  if (st != STATUS_OK) return st;
  return PCD_MIFARE_Transceive(buffer, bufferSize);
}

MFRC522::StatusCode MFRC522::PCD_MIFARE_Transceive(byte *sendData, byte sendLen,
                                                   bool acceptTimeout) {
  if (!sendData || sendLen > 16) return STATUS_INVALID;
  byte cmdBuffer[18];
  for (byte i = 0; i < sendLen; i++) cmdBuffer[i] = sendData[i];
  StatusCode st = PCD_CalculateCRC(cmdBuffer, sendLen, &cmdBuffer[sendLen]);
  if (st != STATUS_OK) return st;
  byte ackBuf[18];
  byte ackLen = sizeof(ackBuf);
  byte validBits = 0;
  st = PCD_TransceiveData(cmdBuffer, (byte)(sendLen + 2), ackBuf, &ackLen, &validBits);
  if (acceptTimeout && st == STATUS_TIMEOUT) return STATUS_OK;
  if (st != STATUS_OK) return st;
  if (ackLen != 1 || validBits != 4) return STATUS_ERROR;
  if (ackBuf[0] != MF_ACK) return STATUS_MIFARE_NACK;
  return STATUS_OK;
}

bool MFRC522::PICC_IsNewCardPresent() {
  byte bufferATQA[2] = {0, 0};
  byte bufferSize = sizeof(bufferATQA);
  PCD_WriteRegister(TxModeReg, 0x00);
  PCD_WriteRegister(RxModeReg, 0x00);
  PCD_WriteRegister(ModWidthReg, 0x26);
  StatusCode result = PICC_RequestA(bufferATQA, &bufferSize);
  return (result == STATUS_OK || result == STATUS_COLLISION);
}

bool MFRC522::PICC_ReadCardSerial() {
  return PICC_Select(&uid) == STATUS_OK;
}

MFRC522::PICC_Type MFRC522::PICC_GetType(byte sak) {
  sak &= 0x7FU;
  switch (sak) {
    case 0x04: return PICC_TYPE_NOT_COMPLETE;
    case 0x09: return PICC_TYPE_MIFARE_MINI;
    case 0x08: return PICC_TYPE_MIFARE_1K;
    case 0x18: return PICC_TYPE_MIFARE_4K;
    case 0x00: return PICC_TYPE_MIFARE_UL;
    case 0x10:
    case 0x11: return PICC_TYPE_MIFARE_PLUS;
    case 0x01: return PICC_TYPE_TNP3XXX;
    case 0x20: return PICC_TYPE_ISO_14443_4;
    case 0x40: return PICC_TYPE_ISO_18092;
    default: return PICC_TYPE_UNKNOWN;
  }
}

const __FlashStringHelper *MFRC522::GetStatusCodeName(StatusCode code) {
  switch (code) {
    case STATUS_OK: return F("Success.");
    case STATUS_ERROR: return F("Error in communication.");
    case STATUS_COLLISION: return F("Collision detected.");
    case STATUS_TIMEOUT: return F("Timeout in communication.");
    case STATUS_NO_ROOM: return F("A buffer is not big enough.");
    case STATUS_INTERNAL_ERROR: return F("Internal error in the code.");
    case STATUS_INVALID: return F("Invalid argument.");
    case STATUS_CRC_WRONG: return F("The CRC_A does not match.");
    case STATUS_MIFARE_NACK: return F("A MIFARE PICC responded with NAK.");
    default: return F("Unknown error");
  }
}

const __FlashStringHelper *MFRC522::PICC_GetTypeName(PICC_Type type) {
  switch (type) {
    case PICC_TYPE_ISO_14443_4: return F("PICC compliant with ISO/IEC 14443-4");
    case PICC_TYPE_ISO_18092: return F("PICC compliant with ISO/IEC 18092 (NFC)");
    case PICC_TYPE_MIFARE_MINI: return F("MIFARE Mini, 320 bytes");
    case PICC_TYPE_MIFARE_1K: return F("MIFARE 1KB");
    case PICC_TYPE_MIFARE_4K: return F("MIFARE 4KB");
    case PICC_TYPE_MIFARE_UL: return F("MIFARE Ultralight or Ultralight C");
    case PICC_TYPE_MIFARE_PLUS: return F("MIFARE Plus");
    case PICC_TYPE_MIFARE_DESFIRE: return F("MIFARE DESFire");
    case PICC_TYPE_TNP3XXX: return F("MIFARE TNP3XXX");
    case PICC_TYPE_NOT_COMPLETE: return F("SAK indicates UID is not complete.");
    default: return F("Unknown type");
  }
}

void MFRC522::PCD_DumpVersionToSerial() {
  byte v = PCD_ReadRegister(VersionReg);
  Serial.print(F("Firmware Version: 0x"));
  Serial.println(v, HEX);
}
