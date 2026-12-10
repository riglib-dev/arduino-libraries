// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "SD.h"
#include <string.h>

namespace {
constexpr uint8_t MAX_OPEN_FILES = 4;
constexpr uint16_t FAT16_EOC = 0xFFF8;
constexpr uint16_t DOS_DEFAULT_DATE = 0x5D7B;

struct SdFileSlot {
  bool inUse;
  uint8_t refs;
  uint8_t mode;
  bool isDir;
  bool isRoot;
  bool dirDirty;
  uint32_t dirEntryLba;
  uint16_t dirEntryOffset;
  uint16_t firstCluster;
  uint16_t curCluster;
  uint16_t curClusterIdx;
  uint32_t fileSize;
  uint32_t pos;
  uint32_t dirScanIndex;
  char name[13];
};

SdFileSlot g_slots[MAX_OPEN_FILES];

uint16_t rd16(const uint8_t *p) {
  return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

uint32_t rd32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void wr16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)((v >> 8) & 0xFF);
}

void wr32(uint8_t *p, uint32_t v) {
  p[0] = (uint8_t)(v & 0xFF);
  p[1] = (uint8_t)((v >> 8) & 0xFF);
  p[2] = (uint8_t)((v >> 16) & 0xFF);
  p[3] = (uint8_t)((v >> 24) & 0xFF);
}

char toUpperAscii(char c) {
  return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}
} // namespace

SDClass SD;

// ---------------- File Handle ----------------

File::File() : _slot(-1) {}

File::File(int8_t slot) : _slot(slot) {
  if (_slot >= 0) SD.addRef(_slot);
}

File::File(const File &other) : _slot(other._slot) {
  if (_slot >= 0) SD.addRef(_slot);
}

File &File::operator=(const File &other) {
  if (this != &other) {
    if (_slot >= 0) SD.releaseRef(_slot);
    _slot = other._slot;
    if (_slot >= 0) SD.addRef(_slot);
  }
  return *this;
}

File::~File() {
  if (_slot >= 0) {
    SD.releaseRef(_slot);
    _slot = -1;
  }
}

File::operator bool() const {
  return _slot >= 0 && _slot < (int8_t)MAX_OPEN_FILES && g_slots[_slot].inUse;
}

const char *File::name() const {
  if (!(*this)) return "";
  return g_slots[_slot].name;
}

bool File::isDirectory() const {
  return (*this) && g_slots[_slot].isDir;
}

uint32_t File::position() const {
  return (*this) ? g_slots[_slot].pos : 0;
}

uint32_t File::size() const {
  return (*this) ? g_slots[_slot].fileSize : 0;
}

int File::available() {
  if (!(*this) || g_slots[_slot].isDir) return 0;
  uint32_t rem = g_slots[_slot].pos < g_slots[_slot].fileSize ? (g_slots[_slot].fileSize - g_slots[_slot].pos) : 0;
  return rem > 32767UL ? 32767 : (int)rem;
}

int File::peek() {
  if (!(*this) || g_slots[_slot].isDir) return -1;
  return SD.readSlotByte(_slot, false);
}

int File::read() {
  if (!(*this) || g_slots[_slot].isDir) return -1;
  return SD.readSlotByte(_slot, true);
}

int File::read(void *buf, uint16_t nbyte) {
  if (!(*this) || g_slots[_slot].isDir || !buf) return -1;
  uint8_t *out = static_cast<uint8_t *>(buf);
  uint16_t count = 0;
  while (count < nbyte) {
    int c = SD.readSlotByte(_slot, true);
    if (c < 0) break;
    out[count++] = (uint8_t)c;
  }
  return (int)count;
}

size_t File::write(uint8_t b) {
  return write(&b, 1);
}

size_t File::write(const uint8_t *buf, size_t size) {
  if (!(*this) || g_slots[_slot].isDir || !buf || size == 0) return 0;
  return SD.writeSlotBytes(_slot, buf, size);
}

bool File::seek(uint32_t pos) {
  if (!(*this) || g_slots[_slot].isDir) return false;
  return SD.seekSlot(_slot, pos);
}

void File::flush() {
  if (*this) SD.flushSlot(_slot);
}

void File::close() {
  if (_slot >= 0) {
    int8_t s = _slot;
    _slot = -1;
    SD.closeSlot(s);
  }
}

void File::rewindDirectory() {
  if ((*this) && g_slots[_slot].isDir) {
    g_slots[_slot].dirScanIndex = 0;
  }
}

File File::openNextFile(uint8_t mode) {
  if (!(*this) || !g_slots[_slot].isDir) return File();
  return SD.nextDirEntry(_slot, mode);
}

// ---------------- SDClass SPI & FAT16 Core ----------------

SDClass::SDClass()
    : _csPin(SS),
      _spiClock(4000000UL),
      _mounted(false),
      _sdhc(true),
      _sectorsPerCluster(4),
      _rootEntries(512),
      _fatSectors(32),
      _numFats(2),
      _fat1Lba(2),
      _rootDirLba(66),
      _rootSectors(32),
      _dataStartLba(98),
      _maxCluster(2),
      _secLba(0),
      _secValid(false),
      _secDirty(false) {}

bool SDClass::begin(uint8_t csPin) {
  return begin(4000000UL, csPin);
}

bool SDClass::begin(uint32_t clock, uint8_t csPin) {
  end();
  _csPin = csPin;
  _spiClock = clock > 0 ? clock : 4000000UL;
  if (!initCard(_csPin, _spiClock)) return false;
  if (!mountFat16()) return false;
  _mounted = true;
  return true;
}

void SDClass::end() {
  for (uint8_t i = 0; i < MAX_OPEN_FILES; i++) {
    if (g_slots[i].inUse) closeSlot((int8_t)i);
  }
  flushSector();
  _mounted = false;
  _secValid = false;
  _secDirty = false;
}

bool SDClass::waitReady(uint16_t retries) {
  while (retries--) {
    if (SPI.transfer(0xFF) == 0xFF) return true;
  }
  return false;
}

uint8_t SDClass::sendCommand(uint8_t cmd, uint32_t arg, uint8_t crc) {
  waitReady(500);
  SPI.transfer((uint8_t)(0x40 | (cmd & 0x3F)));
  SPI.transfer((uint8_t)(arg >> 24));
  SPI.transfer((uint8_t)(arg >> 16));
  SPI.transfer((uint8_t)(arg >> 8));
  SPI.transfer((uint8_t)(arg & 0xFF));
  SPI.transfer(crc);

  for (uint8_t i = 0; i < 16; i++) {
    uint8_t r = SPI.transfer(0xFF);
    if ((r & 0x80) == 0) return r;
  }
  return 0xFF;
}

bool SDClass::initCard(uint8_t csPin, uint32_t clockHz) {
  pinMode(csPin, OUTPUT);
  digitalWrite(csPin, HIGH);
  SPI.begin();

  // At least 74 clocks with CS high
  SPI.beginTransaction(SPISettings(400000UL, MSBFIRST, SPI_MODE0));
  for (uint8_t i = 0; i < 10; i++) SPI.transfer(0xFF);
  SPI.endTransaction();

  SPI.beginTransaction(SPISettings(400000UL, MSBFIRST, SPI_MODE0));
  digitalWrite(csPin, LOW);

  uint8_t r1 = 0xFF;
  for (uint8_t attempt = 0; attempt < 5; attempt++) {
    r1 = sendCommand(0, 0, 0x95);
    if (r1 == 0x01) break;
  }
  if (r1 != 0x01) {
    digitalWrite(csPin, HIGH);
    SPI.transfer(0xFF);
    SPI.endTransaction();
    return false;
  }

  // CMD8 check SD v2.0
  uint8_t r8 = sendCommand(8, 0x000001AAUL, 0x87);
  bool v2 = false;
  if (r8 == 0x01) {
    uint8_t b0 = SPI.transfer(0xFF);
    uint8_t b1 = SPI.transfer(0xFF);
    uint8_t b2 = SPI.transfer(0xFF);
    uint8_t b3 = SPI.transfer(0xFF);
    (void)b0;
    (void)b1;
    if ((b2 & 0x0F) == 0x01 && b3 == 0xAA) v2 = true;
  }

  // Initialize via ACMD41 (or CMD1 fallback)
  bool ready = false;
  for (uint16_t i = 0; i < 200; i++) {
    sendCommand(55, 0, 0x65);
    uint8_t acmd = sendCommand(41, v2 ? 0x40000000UL : 0UL, v2 ? 0x77 : 0xE5);
    if (acmd == 0x00) {
      ready = true;
      break;
    }
    if ((acmd & 0x04) != 0) {
      if (sendCommand(1, 0, 0xF9) == 0x00) {
        ready = true;
        v2 = false;
        break;
      }
    }
  }
  if (!ready) {
    digitalWrite(csPin, HIGH);
    SPI.transfer(0xFF);
    SPI.endTransaction();
    return false;
  }

  _sdhc = false;
  if (v2 && sendCommand(58, 0, 0xFD) == 0x00) {
    uint8_t ocr0 = SPI.transfer(0xFF);
    SPI.transfer(0xFF);
    SPI.transfer(0xFF);
    SPI.transfer(0xFF);
    _sdhc = (ocr0 & 0x40) != 0;
  }
  if (!_sdhc) {
    sendCommand(16, 512UL, 0xFF);
  }

  digitalWrite(csPin, HIGH);
  SPI.transfer(0xFF);
  SPI.endTransaction();
  _spiClock = clockHz;
  return true;
}

bool SDClass::cardReadBlock(uint32_t lba, uint8_t *dst) {
  uint32_t addr = _sdhc ? lba : (lba << 9);
  SPI.beginTransaction(SPISettings(_spiClock, MSBFIRST, SPI_MODE0));
  digitalWrite(_csPin, LOW);

  bool ok = false;
  if (sendCommand(17, addr, 0xFF) == 0x00) {
    uint8_t token = 0xFF;
    for (uint16_t i = 0; i < 2000; i++) {
      token = SPI.transfer(0xFF);
      if (token != 0xFF) break;
    }
    if (token == 0xFE) {
      for (uint16_t i = 0; i < 512; i++) dst[i] = SPI.transfer(0xFF);
      SPI.transfer(0xFF); // CRC hi
      SPI.transfer(0xFF); // CRC lo
      ok = true;
    }
  }

  digitalWrite(_csPin, HIGH);
  SPI.transfer(0xFF);
  SPI.endTransaction();
  return ok;
}

bool SDClass::cardWriteBlock(uint32_t lba, const uint8_t *src) {
  uint32_t addr = _sdhc ? lba : (lba << 9);
  SPI.beginTransaction(SPISettings(_spiClock, MSBFIRST, SPI_MODE0));
  digitalWrite(_csPin, LOW);

  bool ok = false;
  if (sendCommand(24, addr, 0xFF) == 0x00) {
    SPI.transfer(0xFF);
    SPI.transfer(0xFE); // Data start token
    for (uint16_t i = 0; i < 512; i++) SPI.transfer(src[i]);
    SPI.transfer(0xFF); // Dummy CRC
    SPI.transfer(0xFF);
    uint8_t resp = SPI.transfer(0xFF);
    if ((resp & 0x1F) == 0x05) {
      waitReady(5000);
      ok = true;
    }
  }

  digitalWrite(_csPin, HIGH);
  SPI.transfer(0xFF);
  SPI.endTransaction();
  return ok;
}

bool SDClass::flushSector() {
  if (!_secValid || !_secDirty) return true;
  if (!cardWriteBlock(_secLba, _secBuf)) return false;
  _secDirty = false;
  return true;
}

bool SDClass::readSector(uint32_t lba) {
  if (_secValid && _secLba == lba) return true;
  if (!flushSector()) return false;
  if (!cardReadBlock(lba, _secBuf)) return false;
  _secLba = lba;
  _secValid = true;
  _secDirty = false;
  return true;
}

void SDClass::markSectorDirty() {
  if (_secValid) _secDirty = true;
}

bool SDClass::mountFat16() {
  if (!readSector(0)) return false;
  if (_secBuf[510] != 0x55 || _secBuf[511] != 0xAA) return false;

  uint32_t partLba = 0;
  // Detect MBR vs direct BPB
  bool looksLikeBpb = (_secBuf[0] == 0xEB || _secBuf[0] == 0xE9) && rd16(&_secBuf[11]) == 512 &&
                      _secBuf[16] >= 1 && _secBuf[16] <= 2 && rd16(&_secBuf[22]) > 0;
  if (!looksLikeBpb) {
    uint8_t ptype = _secBuf[0x1BE + 4];
    partLba = rd32(&_secBuf[0x1BE + 8]);
    if (ptype == 0 || partLba == 0) return false;
    if (!readSector(partLba)) return false;
    if (_secBuf[510] != 0x55 || _secBuf[511] != 0xAA) return false;
  }

  uint16_t bytesPerSec = rd16(&_secBuf[11]);
  _sectorsPerCluster = _secBuf[13];
  uint16_t reserved = rd16(&_secBuf[14]);
  _numFats = _secBuf[16];
  _rootEntries = rd16(&_secBuf[17]);
  uint32_t totalSecs = rd16(&_secBuf[19]);
  if (totalSecs == 0) totalSecs = rd32(&_secBuf[32]);
  _fatSectors = rd16(&_secBuf[22]);

  if (bytesPerSec != 512 || _sectorsPerCluster == 0 || _fatSectors == 0 || _rootEntries == 0) {
    return false;
  }

  _fat1Lba = partLba + reserved;
  _rootDirLba = _fat1Lba + (uint32_t)_numFats * _fatSectors;
  _rootSectors = ((uint32_t)_rootEntries * 32UL + 511UL) / 512UL;
  _dataStartLba = _rootDirLba + _rootSectors;
  uint32_t dataSecs = totalSecs > (reserved + (uint32_t)_numFats * _fatSectors + _rootSectors)
                          ? (totalSecs - (reserved + (uint32_t)_numFats * _fatSectors + _rootSectors))
                          : 0;
  uint32_t clusters = dataSecs / _sectorsPerCluster;
  if (clusters < 2) return false;
  _maxCluster = clusters > 65520UL ? 65520U : (uint16_t)(clusters + 1);
  return true;
}

uint32_t SDClass::clusterToLba(uint16_t cluster) const {
  return _dataStartLba + (uint32_t)(cluster - 2) * _sectorsPerCluster;
}

uint16_t SDClass::readFat(uint16_t cluster) {
  if (cluster < 2 || cluster > _maxCluster) return 0xFFFF;
  uint32_t fatSec = _fat1Lba + (cluster / 256U);
  uint16_t off = (uint16_t)((cluster % 256U) * 2U);
  if (!readSector(fatSec)) return 0xFFFF;
  return rd16(&_secBuf[off]);
}

bool SDClass::writeFat(uint16_t cluster, uint16_t value) {
  if (cluster < 2 || cluster > _maxCluster) return false;
  uint32_t relSec = cluster / 256U;
  uint16_t off = (uint16_t)((cluster % 256U) * 2U);
  for (uint8_t f = 0; f < _numFats; f++) {
    uint32_t lba = _fat1Lba + (uint32_t)f * _fatSectors + relSec;
    if (!readSector(lba)) return false;
    wr16(&_secBuf[off], value);
    markSectorDirty();
  }
  return true;
}

uint16_t SDClass::allocCluster(uint16_t linkPrev) {
  for (uint16_t clus = 2; clus <= _maxCluster; clus++) {
    if (readFat(clus) == 0) {
      if (!writeFat(clus, 0xFFFF)) return 0;
      if (linkPrev >= 2) {
        if (!writeFat(linkPrev, clus)) return 0;
      }
      // Zero-initialize newly allocated cluster sectors
      uint32_t baseLba = clusterToLba(clus);
      for (uint8_t s = 0; s < _sectorsPerCluster; s++) {
        if (!flushSector()) return 0;
        memset(_secBuf, 0, 512);
        _secLba = baseLba + s;
        _secValid = true;
        _secDirty = true;
      }
      return clus;
    }
  }
  return 0;
}

void SDClass::freeClusterChain(uint16_t startCluster) {
  uint16_t clus = startCluster;
  uint16_t guard = 0;
  while (clus >= 2 && clus <= _maxCluster && guard < 8192) {
    guard++;
    uint16_t next = readFat(clus);
    writeFat(clus, 0x0000);
    if (next >= FAT16_EOC || next < 2) break;
    clus = next;
  }
}

bool SDClass::format83(const char *segment, uint8_t segLen, char out11[11]) {
  if (!segment || segLen == 0) return false;
  memset(out11, ' ', 11);
  int dot = -1;
  for (uint8_t i = 0; i < segLen; i++) {
    if (segment[i] == '.') dot = (int)i;
  }
  uint8_t baseLen = dot >= 0 ? (uint8_t)dot : segLen;
  if (baseLen == 0) return false;
  uint8_t dst = 0;
  for (uint8_t i = 0; i < baseLen && dst < 8; i++) {
    char c = toUpperAscii(segment[i]);
    if (c == ' ' || c == '/' || c == '\\') continue;
    out11[dst++] = c;
  }
  if (dst == 0) return false;
  if (dot >= 0) {
    dst = 8;
    for (uint8_t i = (uint8_t)(dot + 1); i < segLen && dst < 11; i++) {
      char c = toUpperAscii(segment[i]);
      if (c == ' ' || c == '/' || c == '\\') continue;
      out11[dst++] = c;
    }
  }
  return true;
}

void SDClass::decode83(const uint8_t raw[11], char out[13]) {
  uint8_t n = 0;
  int8_t lastBase = 7;
  while (lastBase >= 0 && raw[lastBase] == ' ') lastBase--;
  for (int8_t i = 0; i <= lastBase; i++) out[n++] = (char)raw[i];
  int8_t lastExt = 10;
  while (lastExt >= 8 && raw[lastExt] == ' ') lastExt--;
  if (lastExt >= 8) {
    out[n++] = '.';
    for (int8_t i = 8; i <= lastExt; i++) out[n++] = (char)raw[i];
  }
  out[n] = '\0';
}

bool SDClass::findEntryInDir(uint16_t dirCluster, const char name11[11], DirEntryLoc *out) {
  if (dirCluster == 0) {
    for (uint32_t s = 0; s < _rootSectors; s++) {
      uint32_t lba = _rootDirLba + s;
      if (!readSector(lba)) return false;
      for (uint16_t off = 0; off < 512; off += 32) {
        uint8_t first = _secBuf[off];
        if (first == 0x00) return false;
        if (first == 0xE5) continue;
        uint8_t attr = _secBuf[off + 11];
        if (attr == 0x0F || (attr & 0x08) != 0) continue;
        if (memcmp(&_secBuf[off], name11, 11) == 0) {
          if (out) {
            out->lba = lba;
            out->offset = off;
            out->firstCluster = rd16(&_secBuf[off + 26]);
            out->fileSize = rd32(&_secBuf[off + 28]);
            out->attr = attr;
            decode83(&_secBuf[off], out->name);
          }
          return true;
        }
      }
    }
    return false;
  }

  uint16_t clus = dirCluster;
  uint16_t guard = 0;
  while (clus >= 2 && clus <= _maxCluster && guard < 1024) {
    guard++;
    uint32_t baseLba = clusterToLba(clus);
    for (uint8_t s = 0; s < _sectorsPerCluster; s++) {
      uint32_t lba = baseLba + s;
      if (!readSector(lba)) return false;
      for (uint16_t off = 0; off < 512; off += 32) {
        uint8_t first = _secBuf[off];
        if (first == 0x00) return false;
        if (first == 0xE5) continue;
        uint8_t attr = _secBuf[off + 11];
        if (attr == 0x0F || (attr & 0x08) != 0) continue;
        if (memcmp(&_secBuf[off], name11, 11) == 0) {
          if (out) {
            out->lba = lba;
            out->offset = off;
            out->firstCluster = rd16(&_secBuf[off + 26]);
            out->fileSize = rd32(&_secBuf[off + 28]);
            out->attr = attr;
            decode83(&_secBuf[off], out->name);
          }
          return true;
        }
      }
    }
    uint16_t next = readFat(clus);
    if (next >= FAT16_EOC || next < 2) break;
    clus = next;
  }
  return false;
}

bool SDClass::createEntryInDir(uint16_t dirCluster, const char name11[11], uint8_t attr,
                               uint16_t firstCluster, DirEntryLoc *out) {
  uint32_t freeLba = 0;
  uint16_t freeOff = 0;
  bool found = false;

  if (dirCluster == 0) {
    for (uint32_t s = 0; s < _rootSectors && !found; s++) {
      uint32_t lba = _rootDirLba + s;
      if (!readSector(lba)) return false;
      uint16_t startOff = (s == 0) ? 32 : 0; // preserve volume label at entry 0
      for (uint16_t off = startOff; off < 512; off += 32) {
        if (_secBuf[off] == 0x00 || _secBuf[off] == 0xE5) {
          freeLba = lba;
          freeOff = off;
          found = true;
          break;
        }
      }
    }
  } else {
    uint16_t clus = dirCluster;
    uint16_t prevClus = dirCluster;
    while (clus >= 2 && clus <= _maxCluster && !found) {
      prevClus = clus;
      uint32_t baseLba = clusterToLba(clus);
      for (uint8_t s = 0; s < _sectorsPerCluster && !found; s++) {
        uint32_t lba = baseLba + s;
        if (!readSector(lba)) return false;
        for (uint16_t off = 0; off < 512; off += 32) {
          if (_secBuf[off] == 0x00 || _secBuf[off] == 0xE5) {
            freeLba = lba;
            freeOff = off;
            found = true;
            break;
          }
        }
      }
      if (!found) {
        uint16_t next = readFat(clus);
        if (next >= FAT16_EOC || next < 2) {
          uint16_t grown = allocCluster(prevClus);
          if (grown < 2) return false;
          freeLba = clusterToLba(grown);
          freeOff = 0;
          found = true;
          break;
        }
        clus = next;
      }
    }
  }

  if (!found || !readSector(freeLba)) return false;
  memset(&_secBuf[freeOff], 0, 32);
  memcpy(&_secBuf[freeOff], name11, 11);
  _secBuf[freeOff + 11] = attr;
  wr16(&_secBuf[freeOff + 16], DOS_DEFAULT_DATE);
  wr16(&_secBuf[freeOff + 24], DOS_DEFAULT_DATE);
  wr16(&_secBuf[freeOff + 26], firstCluster);
  wr32(&_secBuf[freeOff + 28], 0);
  markSectorDirty();
  if (!flushSector()) return false;

  if (out) {
    out->lba = freeLba;
    out->offset = freeOff;
    out->firstCluster = firstCluster;
    out->fileSize = 0;
    out->attr = attr;
    decode83(reinterpret_cast<const uint8_t *>(name11), out->name);
  }
  return true;
}

bool SDClass::resolveParentDir(const char *filepath, uint16_t *parentCluster, char leaf11[11],
                               bool *isRoot) {
  if (!filepath) return false;
  while (*filepath == '/' || *filepath == '\\') filepath++;
  size_t len = strlen(filepath);
  while (len > 0 && (filepath[len - 1] == '/' || filepath[len - 1] == '\\')) len--;

  if (len == 0) {
    *parentCluster = 0;
    *isRoot = true;
    return true;
  }
  *isRoot = false;

  uint16_t curDir = 0;
  size_t i = 0;
  while (i < len) {
    size_t start = i;
    while (i < len && filepath[i] != '/' && filepath[i] != '\\') i++;
    uint8_t segLen = (uint8_t)(i - start);
    while (i < len && (filepath[i] == '/' || filepath[i] == '\\')) i++;

    char seg11[11];
    if (!format83(filepath + start, segLen, seg11)) return false;
    if (i >= len) {
      *parentCluster = curDir;
      memcpy(leaf11, seg11, 11);
      return true;
    }

    DirEntryLoc sub;
    if (!findEntryInDir(curDir, seg11, &sub) || (sub.attr & 0x10) == 0 || sub.firstCluster < 2) {
      return false;
    }
    curDir = sub.firstCluster;
  }
  return false;
}

bool SDClass::resolvePath(const char *filepath, DirEntryLoc *out, bool *isRoot) {
  uint16_t parent = 0;
  char leaf11[11];
  if (!resolveParentDir(filepath, &parent, leaf11, isRoot)) return false;
  if (*isRoot) {
    if (out) {
      memset(out, 0, sizeof(*out));
      out->attr = 0x10;
      strcpy(out->name, "/");
    }
    return true;
  }
  return findEntryInDir(parent, leaf11, out);
}

bool SDClass::exists(const char *filepath) {
  if (!_mounted) return false;
  bool isRoot = false;
  return resolvePath(filepath, nullptr, &isRoot);
}

bool SDClass::mkdir(const char *filepath) {
  if (!_mounted) return false;
  uint16_t parent = 0;
  char leaf11[11];
  bool isRoot = false;
  if (!resolveParentDir(filepath, &parent, leaf11, &isRoot) || isRoot) return false;

  DirEntryLoc existing;
  if (findEntryInDir(parent, leaf11, &existing)) {
    return (existing.attr & 0x10) != 0;
  }

  uint16_t dirCluster = allocCluster(0);
  if (dirCluster < 2) return false;

  // Write "." and ".." entries
  uint32_t dirLba = clusterToLba(dirCluster);
  if (!readSector(dirLba)) return false;
  memset(_secBuf, 0, 512);
  memcpy(&_secBuf[0], ".          ", 11);
  _secBuf[11] = 0x10;
  wr16(&_secBuf[26], dirCluster);
  memcpy(&_secBuf[32], "..         ", 11);
  _secBuf[32 + 11] = 0x10;
  wr16(&_secBuf[32 + 26], parent);
  markSectorDirty();
  if (!flushSector()) return false;

  return createEntryInDir(parent, leaf11, 0x10, dirCluster, nullptr);
}

bool SDClass::remove(const char *filepath) {
  if (!_mounted) return false;
  DirEntryLoc loc;
  bool isRoot = false;
  if (!resolvePath(filepath, &loc, &isRoot) || isRoot) return false;
  if ((loc.attr & 0x10) != 0) return false;

  if (loc.firstCluster >= 2) freeClusterChain(loc.firstCluster);
  if (!readSector(loc.lba)) return false;
  _secBuf[loc.offset] = 0xE5;
  markSectorDirty();
  return flushSector();
}

bool SDClass::isDirEmpty(uint16_t dirCluster) {
  if (dirCluster < 2) return false;
  uint16_t clus = dirCluster;
  while (clus >= 2 && clus <= _maxCluster) {
    uint32_t baseLba = clusterToLba(clus);
    for (uint8_t s = 0; s < _sectorsPerCluster; s++) {
      if (!readSector(baseLba + s)) return false;
      for (uint16_t off = 0; off < 512; off += 32) {
        uint8_t first = _secBuf[off];
        if (first == 0x00) return true;
        if (first == 0xE5) continue;
        if (_secBuf[off] == '.' &&
            (_secBuf[off + 1] == ' ' || (_secBuf[off + 1] == '.' && _secBuf[off + 2] == ' '))) {
          continue;
        }
        return false;
      }
    }
    uint16_t next = readFat(clus);
    if (next >= FAT16_EOC || next < 2) break;
    clus = next;
  }
  return true;
}

bool SDClass::rmdir(const char *filepath) {
  if (!_mounted) return false;
  DirEntryLoc loc;
  bool isRoot = false;
  if (!resolvePath(filepath, &loc, &isRoot) || isRoot) return false;
  if ((loc.attr & 0x10) == 0) return false;
  if (loc.firstCluster >= 2 && !isDirEmpty(loc.firstCluster)) return false;

  if (loc.firstCluster >= 2) freeClusterChain(loc.firstCluster);
  if (!readSector(loc.lba)) return false;
  _secBuf[loc.offset] = 0xE5;
  markSectorDirty();
  return flushSector();
}

int8_t SDClass::allocSlot() {
  for (uint8_t i = 0; i < MAX_OPEN_FILES; i++) {
    if (!g_slots[i].inUse) {
      memset(&g_slots[i], 0, sizeof(SdFileSlot));
      g_slots[i].inUse = true;
      return (int8_t)i;
    }
  }
  return -1;
}

void SDClass::addRef(int8_t slot) {
  if (slot >= 0 && slot < (int8_t)MAX_OPEN_FILES && g_slots[slot].inUse) {
    g_slots[slot].refs++;
  }
}

void SDClass::releaseRef(int8_t slot) {
  if (slot < 0 || slot >= (int8_t)MAX_OPEN_FILES || !g_slots[slot].inUse) return;
  if (g_slots[slot].refs > 1) {
    g_slots[slot].refs--;
    return;
  }
  closeSlot(slot);
}

void SDClass::closeSlot(int8_t slot) {
  if (slot < 0 || slot >= (int8_t)MAX_OPEN_FILES || !g_slots[slot].inUse) return;
  flushSlot(slot);
  g_slots[slot].inUse = false;
  g_slots[slot].refs = 0;
}

bool SDClass::flushSlot(int8_t slot) {
  if (slot < 0 || slot >= (int8_t)MAX_OPEN_FILES || !g_slots[slot].inUse) return false;
  if (!flushSector()) return false;
  SdFileSlot &f = g_slots[slot];
  if (f.dirDirty && !f.isRoot) {
    if (!readSector(f.dirEntryLba)) return false;
    wr16(&_secBuf[f.dirEntryOffset + 26], f.firstCluster);
    wr32(&_secBuf[f.dirEntryOffset + 28], f.fileSize);
    markSectorDirty();
    if (!flushSector()) return false;
    f.dirDirty = false;
  }
  return true;
}

File SDClass::open(const char *filepath, uint8_t mode) {
  if (!_mounted || !filepath) return File();
  uint16_t parent = 0;
  char leaf11[11];
  bool isRoot = false;
  if (!resolveParentDir(filepath, &parent, leaf11, &isRoot)) return File();

  DirEntryLoc loc;
  bool found = false;
  if (isRoot) {
    memset(&loc, 0, sizeof(loc));
    loc.attr = 0x10;
    strcpy(loc.name, "/");
    found = true;
  } else {
    found = findEntryInDir(parent, leaf11, &loc);
    if (!found && (mode & (O_WRITE | O_CREAT)) != 0) {
      if (!createEntryInDir(parent, leaf11, 0x20, 0, &loc)) return File();
      found = true;
    }
  }
  if (!found) return File();

  int8_t slot = allocSlot();
  if (slot < 0) return File();
  SdFileSlot &f = g_slots[slot];
  f.mode = mode;
  f.isRoot = isRoot;
  f.isDir = (loc.attr & 0x10) != 0;
  f.dirEntryLba = loc.lba;
  f.dirEntryOffset = loc.offset;
  f.firstCluster = loc.firstCluster;
  f.curCluster = loc.firstCluster;
  f.curClusterIdx = 0;
  f.fileSize = loc.fileSize;
  f.pos = 0;
  f.dirScanIndex = 0;
  strncpy(f.name, loc.name, sizeof(f.name) - 1);
  f.name[sizeof(f.name) - 1] = '\0';

  if (!f.isDir && (mode & O_TRUNC) != 0 && (mode & O_WRITE) != 0) {
    if (f.firstCluster >= 2) freeClusterChain(f.firstCluster);
    f.firstCluster = 0;
    f.curCluster = 0;
    f.curClusterIdx = 0;
    f.fileSize = 0;
    f.pos = 0;
    f.dirDirty = true;
    flushSlot(slot);
  } else if (!f.isDir && (mode & O_APPEND) != 0 && f.fileSize > 0) {
    seekSlot(slot, f.fileSize);
  }

  return File(slot);
}

bool SDClass::seekSlot(int8_t slot, uint32_t pos) {
  if (slot < 0 || slot >= (int8_t)MAX_OPEN_FILES || !g_slots[slot].inUse) return false;
  SdFileSlot &f = g_slots[slot];
  if (pos > f.fileSize) return false;
  uint32_t clusterBytes = (uint32_t)_sectorsPerCluster * 512UL;
  uint16_t targetIdx = (uint16_t)(pos / clusterBytes);

  if (f.firstCluster < 2) {
    f.pos = 0;
    f.curCluster = 0;
    f.curClusterIdx = 0;
    return pos == 0;
  }

  uint16_t clus = f.firstCluster;
  uint16_t idx = 0;
  if (targetIdx >= f.curClusterIdx && f.curCluster >= 2) {
    clus = f.curCluster;
    idx = f.curClusterIdx;
  }
  while (idx < targetIdx) {
    uint16_t next = readFat(clus);
    if (next >= FAT16_EOC || next < 2) {
      // Positioned exactly at end of last cluster
      if (pos == f.fileSize && pos == (uint32_t)(idx + 1) * clusterBytes) {
        f.curCluster = clus;
        f.curClusterIdx = idx;
        f.pos = pos;
        return true;
      }
      return false;
    }
    clus = next;
    idx++;
  }
  f.curCluster = clus;
  f.curClusterIdx = idx;
  f.pos = pos;
  return true;
}

int SDClass::readSlotByte(int8_t slot, bool advance) {
  if (slot < 0 || slot >= (int8_t)MAX_OPEN_FILES || !g_slots[slot].inUse) return -1;
  SdFileSlot &f = g_slots[slot];
  if (f.pos >= f.fileSize || f.firstCluster < 2) return -1;

  uint32_t clusterBytes = (uint32_t)_sectorsPerCluster * 512UL;
  uint16_t wantClusterIdx = (uint16_t)(f.pos / clusterBytes);
  if (wantClusterIdx != f.curClusterIdx) {
    if (!seekSlot(slot, f.pos)) return -1;
  }

  uint32_t offInClus = f.pos % clusterBytes;
  uint32_t lba = clusterToLba(f.curCluster) + (offInClus / 512UL);
  uint16_t offInSec = (uint16_t)(offInClus % 512UL);
  if (!readSector(lba)) return -1;
  uint8_t value = _secBuf[offInSec];
  if (advance) f.pos++;
  return (int)value;
}

size_t SDClass::writeSlotBytes(int8_t slot, const uint8_t *buf, size_t len) {
  if (slot < 0 || slot >= (int8_t)MAX_OPEN_FILES || !g_slots[slot].inUse) return 0;
  SdFileSlot &f = g_slots[slot];
  if ((f.mode & O_WRITE) == 0) return 0;

  uint32_t clusterBytes = (uint32_t)_sectorsPerCluster * 512UL;
  size_t written = 0;

  while (written < len) {
    uint16_t wantIdx = (uint16_t)(f.pos / clusterBytes);
    if (f.firstCluster < 2) {
      uint16_t c = allocCluster(0);
      if (c < 2) break;
      f.firstCluster = c;
      f.curCluster = c;
      f.curClusterIdx = 0;
      f.dirDirty = true;
    } else if (wantIdx > f.curClusterIdx) {
      while (f.curClusterIdx < wantIdx) {
        uint16_t next = readFat(f.curCluster);
        if (next >= FAT16_EOC || next < 2) {
          next = allocCluster(f.curCluster);
          if (next < 2) break;
        }
        f.curCluster = next;
        f.curClusterIdx++;
      }
      if (f.curClusterIdx < wantIdx) break;
    } else if (wantIdx < f.curClusterIdx) {
      if (!seekSlot(slot, f.pos)) break;
    }

    uint32_t offInClus = f.pos % clusterBytes;
    uint32_t lba = clusterToLba(f.curCluster) + (offInClus / 512UL);
    uint16_t offInSec = (uint16_t)(offInClus % 512UL);
    uint16_t chunk = (uint16_t)(512U - offInSec);
    if (chunk > (len - written)) chunk = (uint16_t)(len - written);

    if (!readSector(lba)) break;
    memcpy(&_secBuf[offInSec], buf + written, chunk);
    markSectorDirty();

    written += chunk;
    f.pos += chunk;
    if (f.pos > f.fileSize) {
      f.fileSize = f.pos;
      f.dirDirty = true;
    }
  }
  return written;
}

File SDClass::nextDirEntry(int8_t slot, uint8_t mode) {
  if (slot < 0 || slot >= (int8_t)MAX_OPEN_FILES || !g_slots[slot].inUse) return File();
  SdFileSlot &dir = g_slots[slot];
  if (!dir.isDir) return File();

  while (true) {
    uint32_t idx = dir.dirScanIndex;
    uint32_t lba = 0;
    uint16_t off = (uint16_t)((idx % 16UL) * 32UL);
    uint32_t secIdx = idx / 16UL;

    if (dir.isRoot) {
      if (secIdx >= _rootSectors) return File();
      lba = _rootDirLba + secIdx;
    } else {
      uint16_t clusIdx = (uint16_t)(secIdx / _sectorsPerCluster);
      uint8_t secInClus = (uint8_t)(secIdx % _sectorsPerCluster);
      uint16_t clus = dir.firstCluster;
      for (uint16_t i = 0; i < clusIdx && clus >= 2 && clus <= _maxCluster; i++) {
        uint16_t next = readFat(clus);
        if (next >= FAT16_EOC || next < 2) return File();
        clus = next;
      }
      if (clus < 2 || clus > _maxCluster) return File();
      lba = clusterToLba(clus) + secInClus;
    }

    if (!readSector(lba)) return File();
    dir.dirScanIndex++;

    uint8_t first = _secBuf[off];
    if (first == 0x00) return File();
    if (first == 0xE5) continue;
    uint8_t attr = _secBuf[off + 11];
    if (attr == 0x0F || (attr & 0x08) != 0) continue;
    if (_secBuf[off] == '.' &&
        (_secBuf[off + 1] == ' ' || (_secBuf[off + 1] == '.' && _secBuf[off + 2] == ' '))) {
      continue;
    }

    int8_t childSlot = allocSlot();
    if (childSlot < 0) return File();
    SdFileSlot &child = g_slots[childSlot];
    child.mode = mode;
    child.isRoot = false;
    child.isDir = (attr & 0x10) != 0;
    child.dirEntryLba = lba;
    child.dirEntryOffset = off;
    child.firstCluster = rd16(&_secBuf[off + 26]);
    child.curCluster = child.firstCluster;
    child.curClusterIdx = 0;
    child.fileSize = rd32(&_secBuf[off + 28]);
    child.pos = 0;
    child.dirScanIndex = 0;
    decode83(&_secBuf[off], child.name);
    return File(childSlot);
  }
}
