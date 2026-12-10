// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include "MFRC522.h"

class MFRC522Extended : public MFRC522 {
public:
  typedef struct {
    byte size;
    byte fsc;
    struct {
      bool transmitted;
      bool sameD;
      byte ds;
      byte dr;
    } ta1;
    struct {
      bool transmitted;
      byte fwi;
      byte sfgi;
    } tb1;
    struct {
      bool transmitted;
      bool supportsCID;
      bool supportsNAD;
    } tc1;
    byte data[FIFO_SIZE - 2];
  } Ats;

  typedef struct {
    Uid uid;
    Ats ats;
    bool blockNumber;
  } TagInfo;

  MFRC522Extended() : MFRC522(), tag{} {}
  explicit MFRC522Extended(byte rst) : MFRC522(rst), tag{} {}
  MFRC522Extended(byte ss, byte rst) : MFRC522(ss, rst), tag{} {}

  StatusCode PICC_Select(Uid *uidPtr, byte validBits = 0) override {
    return MFRC522::PICC_Select(uidPtr, validBits);
  }

  TagInfo tag;
};
