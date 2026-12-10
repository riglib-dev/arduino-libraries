// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room SPI SD v2.0 / SDHC + FAT16 file system library.
#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <Stream.h>
#include <stdint.h>

#ifndef O_READ
#define O_READ 0x01
#endif
#ifndef O_RDONLY
#define O_RDONLY O_READ
#endif
#ifndef O_WRITE
#define O_WRITE 0x02
#endif
#ifndef O_WRONLY
#define O_WRONLY O_WRITE
#endif
#ifndef O_RDWR
#define O_RDWR (O_READ | O_WRITE)
#endif
#ifndef O_APPEND
#define O_APPEND 0x04
#endif
#ifndef O_CREAT
#define O_CREAT 0x10
#endif
#ifndef O_TRUNC
#define O_TRUNC 0x40
#endif

#ifndef FILE_READ
#define FILE_READ O_READ
#endif
#ifndef FILE_WRITE
#define FILE_WRITE (O_READ | O_WRITE | O_CREAT | O_APPEND)
#endif

class SDClass;

class File : public Stream {
public:
  File();
  File(const File &other);
  File &operator=(const File &other);
  ~File();

  size_t write(uint8_t b) override;
  size_t write(const uint8_t *buf, size_t size) override;
  using Print::write;

  int read() override;
  int read(void *buf, uint16_t nbyte);
  int peek() override;
  int available() override;
  void flush() override;

  bool seek(uint32_t pos);
  uint32_t position() const;
  uint32_t size() const;
  void close();

  operator bool() const;
  const char *name() const;
  bool isDirectory() const;
  File openNextFile(uint8_t mode = FILE_READ);
  void rewindDirectory();

private:
  friend class SDClass;
  explicit File(int8_t slot);
  int8_t _slot;
};

class SDClass {
public:
  SDClass();

  bool begin(uint8_t csPin = SS);
  bool begin(uint32_t clock, uint8_t csPin);
  void end();

  File open(const char *filepath, uint8_t mode = FILE_READ);
  File open(const String &filepath, uint8_t mode = FILE_READ) { return open(filepath.c_str(), mode); }
  bool exists(const char *filepath);
  bool exists(const String &filepath) { return exists(filepath.c_str()); }
  bool mkdir(const char *filepath);
  bool mkdir(const String &filepath) { return mkdir(filepath.c_str()); }
  bool remove(const char *filepath);
  bool remove(const String &filepath) { return remove(filepath.c_str()); }
  bool rmdir(const char *filepath);
  bool rmdir(const String &filepath) { return rmdir(filepath.c_str()); }

private:
  friend class File;
  struct DirEntryLoc {
    uint32_t lba;
    uint16_t offset;
    uint16_t firstCluster;
    uint32_t fileSize;
    uint8_t attr;
    char name[13];
  };

  bool initCard(uint8_t csPin, uint32_t clockHz);
  bool mountFat16();
  bool readSector(uint32_t lba);
  bool flushSector();
  void markSectorDirty();
  uint8_t sendCommand(uint8_t cmd, uint32_t arg, uint8_t crc);
  bool waitReady(uint16_t retries = 5000);
  bool cardReadBlock(uint32_t lba, uint8_t *dst);
  bool cardWriteBlock(uint32_t lba, const uint8_t *src);

  uint32_t clusterToLba(uint16_t cluster) const;
  uint16_t readFat(uint16_t cluster);
  bool writeFat(uint16_t cluster, uint16_t value);
  uint16_t allocCluster(uint16_t linkPrev);
  void freeClusterChain(uint16_t startCluster);

  static bool format83(const char *segment, uint8_t segLen, char out11[11]);
  static void decode83(const uint8_t raw[11], char out[13]);

  bool findEntryInDir(uint16_t dirCluster, const char name11[11], DirEntryLoc *out);
  bool createEntryInDir(uint16_t dirCluster, const char name11[11], uint8_t attr, uint16_t firstCluster,
                        DirEntryLoc *out);
  bool resolveParentDir(const char *filepath, uint16_t *parentCluster, char leaf11[11], bool *isRoot);
  bool resolvePath(const char *filepath, DirEntryLoc *out, bool *isRoot);
  bool isDirEmpty(uint16_t dirCluster);

  int8_t allocSlot();
  void addRef(int8_t slot);
  void releaseRef(int8_t slot);
  void closeSlot(int8_t slot);
  bool flushSlot(int8_t slot);
  bool seekSlot(int8_t slot, uint32_t pos);
  int readSlotByte(int8_t slot, bool advance);
  size_t writeSlotBytes(int8_t slot, const uint8_t *buf, size_t len);
  File nextDirEntry(int8_t slot, uint8_t mode);

  uint8_t _csPin;
  uint32_t _spiClock;
  bool _mounted;
  bool _sdhc;

  // FAT16 geometry parsed from BPB
  uint8_t _sectorsPerCluster;
  uint16_t _rootEntries;
  uint16_t _fatSectors;
  uint8_t _numFats;
  uint32_t _fat1Lba;
  uint32_t _rootDirLba;
  uint32_t _rootSectors;
  uint32_t _dataStartLba;
  uint16_t _maxCluster;

  // Shared 512-byte sector cache (AVR-friendly SRAM footprint)
  uint8_t _secBuf[512];
  uint32_t _secLba;
  bool _secValid;
  bool _secDirty;
};

extern SDClass SD;
