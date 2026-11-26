// Byte offsets checked against REFERENCES §8: Microsoft's exFAT
// specification §3.1 and the BIOS parameter block / MBR layouts.
#include "fs_parse.h"
#include <string.h>
#include "config.h"

namespace {

// Type labels
constexpr uint16_t kExfatLabelAt = 3;  // "EXFAT   "
constexpr uint16_t kNtfsLabelAt = 3;   // "NTFS    "
constexpr uint16_t kFat16LabelAt = 54; // "FAT12   " / "FAT16   "
constexpr uint16_t kFat32LabelAt = 82; // "FAT32   "

// exFAT boot sector
constexpr uint16_t kExfatVolumeLengthAt = 72;        // 64-bit, in sectors
constexpr uint16_t kExfatBytesPerSectorShiftAt = 108; // 9 = 512 bytes
constexpr uint8_t kExfatShift512 = 9;

// FAT BIOS parameter block
constexpr uint16_t kBpbBytesPerSectorAt = 11;
constexpr uint16_t kBpbTotalSectors16At = 19; // 0 = use the 32-bit field
constexpr uint16_t kBpbTotalSectors32At = 32;

constexpr uint16_t kBootSignatureAt = 510; // 55 AA

// MBR partition entry
constexpr uint8_t kMbrEntrySize = 16;
constexpr uint8_t kMbrEntryTypeAt = 4;
constexpr uint8_t kMbrEntryStartAt = 8;
constexpr uint8_t kMbrEntryBlocksAt = 12;

uint16_t read_le16(const uint8_t *p) {
  return (uint16_t)(p[0] | (p[1] << 8));
}

uint32_t read_le32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
         ((uint32_t)p[3] << 24);
}

bool has_label(const uint8_t *vbr, uint16_t at, const char *label) {
  return memcmp(vbr + at, label, strlen(label)) == 0;
}

} // namespace

FsType fs_detect(const uint8_t *vbr) {
  if (has_label(vbr, kExfatLabelAt, "EXFAT   ")) {
    return FsType::kExfat;
  }
  if (has_label(vbr, kFat32LabelAt, "FAT32   ")) {
    return FsType::kFat32;
  }
  if (has_label(vbr, kFat16LabelAt, "FAT1")) {
    return FsType::kFat12or16;
  }
  if (has_label(vbr, kNtfsLabelAt, "NTFS    ")) {
    return FsType::kNtfs;
  }
  return FsType::kUnknown;
}

const char *fs_name(FsType type) {
  switch (type) {
  case FsType::kExfat: return "exFAT";
  case FsType::kFat32: return "FAT32";
  case FsType::kFat12or16: return "FAT12/FAT16";
  case FsType::kNtfs: return "NTFS (not supported)";
  default: return "unrecognized";
  }
}

bool fs_is_fat_or_exfat(FsType type) {
  return type == FsType::kExfat || type == FsType::kFat32 ||
         type == FsType::kFat12or16;
}

bool fs_check_vbr(const uint8_t *vbr, uint32_t blocks) {
  switch (fs_detect(vbr)) {
  case FsType::kExfat:
    // 512-byte sectors, and a volume length that fits: its high 32 bits
    // must be 0, its low 32 bits at most `blocks`
    return vbr[kExfatBytesPerSectorShiftAt] == kExfatShift512 &&
           read_le32(vbr + kExfatVolumeLengthAt + 4) == 0 &&
           read_le32(vbr + kExfatVolumeLengthAt) <= blocks;
  case FsType::kFat32:
  case FsType::kFat12or16: {
    uint16_t const total16 = read_le16(vbr + kBpbTotalSectors16At);
    uint32_t const total =
        total16 ? total16 : read_le32(vbr + kBpbTotalSectors32At);
    return read_le16(vbr + kBpbBytesPerSectorAt) == kBlockSize &&
           total <= blocks;
  }
  default:
    return false;
  }
}

bool has_boot_signature(const uint8_t *sector) {
  return sector[kBootSignatureAt] == 0x55 &&
         sector[kBootSignatureAt + 1] == 0xAA;
}

MbrEntry mbr_entry(const uint8_t *table, uint8_t i) {
  const uint8_t *e = table + kMbrEntrySize * i;
  return MbrEntry{e[kMbrEntryTypeAt], read_le32(e + kMbrEntryStartAt),
                  read_le32(e + kMbrEntryBlocksAt)};
}
