// PC unit tests for src/fs_parse.cpp (the drive checks' parsing).
// Run with: pio test -e native
#include <string.h>
#include <unity.h>
#include "fs_parse.h"

namespace {

uint8_t s_vbr[512];

void put16(uint8_t *p, uint16_t v) {
  p[0] = (uint8_t)v;
  p[1] = (uint8_t)(v >> 8);
}

void put32(uint8_t *p, uint32_t v) {
  for (int i = 0; i < 4; i++) {
    p[i] = (uint8_t)(v >> (8 * i));
  }
}

// exFAT boot sector: 512-byte sectors, volume of `sectors`
void make_exfat(uint32_t sectors) {
  memset(s_vbr, 0, sizeof(s_vbr));
  memcpy(s_vbr + 3, "EXFAT   ", 8);
  put32(s_vbr + 72, sectors);
  s_vbr[108] = 9;
}

// FAT32 boot sector: 512-byte sectors, 32-bit total of `sectors`
void make_fat32(uint32_t sectors) {
  memset(s_vbr, 0, sizeof(s_vbr));
  put16(s_vbr + 11, 512);
  put32(s_vbr + 32, sectors);
  memcpy(s_vbr + 82, "FAT32   ", 8);
}

// FAT16 boot sector: 512-byte sectors, 16-bit total of `sectors`
void make_fat16(uint16_t sectors) {
  memset(s_vbr, 0, sizeof(s_vbr));
  put16(s_vbr + 11, 512);
  put16(s_vbr + 19, sectors);
  memcpy(s_vbr + 54, "FAT16   ", 8);
}

} // namespace

void setUp(void) {}
void tearDown(void) {}

//--------------------------------------------------------------------+
// fs_detect / fs_name
//--------------------------------------------------------------------+
void test_detects_each_type(void) {
  make_exfat(100);
  TEST_ASSERT_TRUE(fs_detect(s_vbr) == FsType::kExfat);
  make_fat32(100);
  TEST_ASSERT_TRUE(fs_detect(s_vbr) == FsType::kFat32);
  make_fat16(100);
  TEST_ASSERT_TRUE(fs_detect(s_vbr) == FsType::kFat12or16);
  memset(s_vbr, 0, sizeof(s_vbr));
  memcpy(s_vbr + 3, "NTFS    ", 8);
  TEST_ASSERT_TRUE(fs_detect(s_vbr) == FsType::kNtfs);
  memset(s_vbr, 0, sizeof(s_vbr));
  TEST_ASSERT_TRUE(fs_detect(s_vbr) == FsType::kUnknown);
}

void test_only_fat_and_exfat_count(void) {
  TEST_ASSERT_TRUE(fs_is_fat_or_exfat(FsType::kExfat));
  TEST_ASSERT_TRUE(fs_is_fat_or_exfat(FsType::kFat32));
  TEST_ASSERT_TRUE(fs_is_fat_or_exfat(FsType::kFat12or16));
  TEST_ASSERT_FALSE(fs_is_fat_or_exfat(FsType::kNtfs));
  TEST_ASSERT_FALSE(fs_is_fat_or_exfat(FsType::kUnknown));
}

void test_names(void) {
  TEST_ASSERT_EQUAL_STRING("exFAT", fs_name(FsType::kExfat));
  TEST_ASSERT_EQUAL_STRING("unrecognized", fs_name(FsType::kUnknown));
}

//--------------------------------------------------------------------+
// fs_check_vbr
//--------------------------------------------------------------------+
void test_exfat_accepted_when_it_fits(void) {
  make_exfat(1000);
  TEST_ASSERT_TRUE(fs_check_vbr(s_vbr, 1000));
  TEST_ASSERT_FALSE(fs_check_vbr(s_vbr, 999));
}

void test_exfat_rejects_4k_sectors(void) {
  make_exfat(1000);
  s_vbr[108] = 12; // 4096-byte sectors
  TEST_ASSERT_FALSE(fs_check_vbr(s_vbr, 1000));
}

void test_exfat_rejects_volume_over_4g_sectors(void) {
  make_exfat(10);
  put32(s_vbr + 76, 1); // high half of the 64-bit volume length
  TEST_ASSERT_FALSE(fs_check_vbr(s_vbr, 0xFFFFFFFF));
}

void test_fat32_accepted_when_it_fits(void) {
  make_fat32(2000);
  TEST_ASSERT_TRUE(fs_check_vbr(s_vbr, 2000));
  TEST_ASSERT_FALSE(fs_check_vbr(s_vbr, 1999));
}

void test_fat_rejects_other_sector_sizes(void) {
  make_fat32(2000);
  put16(s_vbr + 11, 4096);
  TEST_ASSERT_FALSE(fs_check_vbr(s_vbr, 2000));
}

void test_fat16_uses_16bit_total(void) {
  make_fat16(100);
  put32(s_vbr + 32, 999999); // ignored: the 16-bit total is set
  TEST_ASSERT_TRUE(fs_check_vbr(s_vbr, 100));
  TEST_ASSERT_FALSE(fs_check_vbr(s_vbr, 99));
}

void test_ntfs_and_unknown_rejected(void) {
  memset(s_vbr, 0, sizeof(s_vbr));
  memcpy(s_vbr + 3, "NTFS    ", 8);
  TEST_ASSERT_FALSE(fs_check_vbr(s_vbr, 0xFFFFFFFF));
  memset(s_vbr, 0, sizeof(s_vbr));
  TEST_ASSERT_FALSE(fs_check_vbr(s_vbr, 0xFFFFFFFF));
}

//--------------------------------------------------------------------+
// Sector 0 and the MBR
//--------------------------------------------------------------------+
void test_boot_signature(void) {
  memset(s_vbr, 0, sizeof(s_vbr));
  TEST_ASSERT_FALSE(has_boot_signature(s_vbr));
  s_vbr[510] = 0x55;
  s_vbr[511] = 0xAA;
  TEST_ASSERT_TRUE(has_boot_signature(s_vbr));
}

void test_mbr_entry_fields(void) {
  uint8_t table[kMbrTableSize] = {};
  uint8_t *e = table + 16 * 2; // entry 2
  e[4] = 0x0C;                 // FAT32 LBA
  put32(e + 8, 2048);
  put32(e + 12, 123456);
  MbrEntry const m = mbr_entry(table, 2);
  TEST_ASSERT_EQUAL_UINT8(0x0C, m.type);
  TEST_ASSERT_EQUAL_UINT32(2048, m.start);
  TEST_ASSERT_EQUAL_UINT32(123456, m.blocks);
  TEST_ASSERT_EQUAL_UINT8(kMbrTypeUnused, mbr_entry(table, 0).type);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_detects_each_type);
  RUN_TEST(test_only_fat_and_exfat_count);
  RUN_TEST(test_names);
  RUN_TEST(test_exfat_accepted_when_it_fits);
  RUN_TEST(test_exfat_rejects_4k_sectors);
  RUN_TEST(test_exfat_rejects_volume_over_4g_sectors);
  RUN_TEST(test_fat32_accepted_when_it_fits);
  RUN_TEST(test_fat_rejects_other_sector_sizes);
  RUN_TEST(test_fat16_uses_16bit_total);
  RUN_TEST(test_ntfs_and_unknown_rejected);
  RUN_TEST(test_boot_signature);
  RUN_TEST(test_mbr_entry_fields);
  return UNITY_END();
}
