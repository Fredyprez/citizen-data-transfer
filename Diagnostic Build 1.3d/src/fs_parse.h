// Parsing of the on-disk structures the drive checks read: the MBR
// partition table and FAT/exFAT boot sectors. Pure functions with no USB
// code, so they also build and run in the PC unit tests
// (test/test_fs_parse, `pio test -e native`).
#pragma once
#include <stdint.h>

//--------------------------------------------------------------------+
// Volume boot sector
//--------------------------------------------------------------------+
enum class FsType : uint8_t { kUnknown, kExfat, kFat32, kFat12or16, kNtfs };

// File system named in a boot sector (by its type label)
FsType fs_detect(const uint8_t *vbr);
const char *fs_name(FsType type);
bool fs_is_fat_or_exfat(FsType type);

// True only for a FAT/exFAT boot sector with 512-byte sectors whose volume
// fits in `blocks` (the partition, or the whole drive with no partition
// table). Anything else (NTFS, APFS, HFS+, unknown) is false.
bool fs_check_vbr(const uint8_t *vbr, uint32_t blocks);

//--------------------------------------------------------------------+
// Sector 0 and the MBR
//--------------------------------------------------------------------+
// Sector 0 ends in 55 AA (MBR or boot sector present)
bool has_boot_signature(const uint8_t *sector);

constexpr uint8_t kMbrPartitions = 4;
constexpr uint16_t kMbrTableOffset = 446; // in sector 0
constexpr uint16_t kMbrTableSize = 64;    // 4 entries of 16 bytes
constexpr uint8_t kMbrTypeUnused = 0x00;
constexpr uint8_t kMbrTypeGptProtective = 0xEE; // the drive is GPT

struct MbrEntry {
  uint8_t type;    // partition type, kMbrTypeUnused = no partition
  uint32_t start;  // first block
  uint32_t blocks; // length in blocks
};

// Entry i (0-3) of the 64-byte partition table
MbrEntry mbr_entry(const uint8_t *table, uint8_t i);
