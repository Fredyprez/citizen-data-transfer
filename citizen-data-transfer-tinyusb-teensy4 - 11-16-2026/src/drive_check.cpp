// Drive checks, run after the drive is identified and before the phone/PC
// sees it. Fail-closed: the drive is presented only once every check has
// passed. A failed read, or anything other than FAT/exFAT in an MBR or
// no-partition layout, rejects it.
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "config.h"
#include "drive_check.h"
#include "device_side.h"
#include "host_side.h"

// DMA target for sector reads; default placement is DTCM (uncached)
static uint8_t s_sector[4096] __attribute__((aligned(32)));
// The MBR's 4 partition entries, kept while each partition is checked
static uint8_t s_mbr[64];

static void reject(const char *why) {
  SerialTinyUSB.printf("  REJECTED: %s\r\n", why);
  s_drive_rejected = true;
}

// Every check passed: show the drive to the phone/PC
static void accept(uint8_t dev_addr) {
#if !BRINGUP_RAMDISK
  passthrough_present(dev_addr, tuh_msc_get_block_count(dev_addr, 0),
                      tuh_msc_get_block_size(dev_addr, 0));
#else
  (void)dev_addr;
#endif
}

// True only for a FAT/exFAT boot sector with 512-byte sectors whose volume
// fits in the space it sits in. Anything else (NTFS, APFS, HFS+, unknown)
// is false.
static bool check_vbr(const uint8_t *vbr, uint32_t blocks) {
  bool ok = false;
  if (memcmp(vbr + 3, "EXFAT   ", 8) == 0) {
    ok = vbr[108] == 9 && tu_unaligned_read32(vbr + 76) == 0 &&
         tu_unaligned_read32(vbr + 72) <= blocks;
  } else if (memcmp(vbr + 82, "FAT32   ", 8) == 0 ||
             memcmp(vbr + 54, "FAT1", 4) == 0) {
    uint32_t const total = tu_unaligned_read16(vbr + 19)
                               ? tu_unaligned_read16(vbr + 19)
                               : tu_unaligned_read32(vbr + 32);
    ok = tu_unaligned_read16(vbr + 11) == 512 && total <= blocks;
  }
  return ok;
}

static void print_fs_type(const uint8_t *vbr) {
  if (memcmp(vbr + 3, "EXFAT   ", 8) == 0) {
    SerialTinyUSB.println("  filesystem: exFAT");
  } else if (memcmp(vbr + 82, "FAT32   ", 8) == 0) {
    SerialTinyUSB.println("  filesystem: FAT32");
  } else if (memcmp(vbr + 54, "FAT1", 4) == 0) {
    SerialTinyUSB.println("  filesystem: FAT12/FAT16");
  } else if (memcmp(vbr + 3, "NTFS    ", 8) == 0) {
    SerialTinyUSB.println("  filesystem: NTFS (not supported)");
  } else {
    SerialTinyUSB.println("  filesystem: unrecognized");
  }
}

static bool partition_read_cb(uint8_t dev_addr,
                              const tuh_msc_complete_data_t *cb_data);

// Read the boot sector of the next used partition, from entry i (0-3) on.
// None left: every partition passed, so present the drive.
static void read_next_partition(uint8_t dev_addr, uint8_t i) {
  for (; i < 4; i++) {
    const uint8_t *pe = s_mbr + 16 * i;
    uint32_t const start = tu_unaligned_read32(pe + 8);
    if (pe[4] != 0 && start != 0) {
      tuh_msc_read10(dev_addr, 0, s_sector, start, 1, partition_read_cb, i);
      return;
    }
  }
  accept(dev_addr);
}

static bool partition_read_cb(uint8_t dev_addr,
                              const tuh_msc_complete_data_t *cb_data) {
  if (cb_data->csw->status != 0) {
    reject("partition boot sector read failed");
    return false;
  }
  uint8_t const i = (uint8_t)cb_data->user_arg;
  print_fs_type(s_sector);
  if (!check_vbr(s_sector, tu_unaligned_read32(s_mbr + 16 * i + 12))) {
    reject("partition is not a valid FAT/exFAT volume");
    return true;
  }
  read_next_partition(dev_addr, i + 1);
  return true;
}

static bool sector0_read_cb(uint8_t dev_addr,
                            const tuh_msc_complete_data_t *cb_data) {
  if (cb_data->csw->status != 0) {
    reject("sector 0 read failed");
    return false;
  }
  if (s_sector[510] != 0x55 || s_sector[511] != 0xAA) {
    reject("sector 0 has no boot signature (blank/unformatted?)");
    return true;
  }

  // Superfloppy: sector 0 is itself the volume boot record
  if (memcmp(s_sector + 3, "EXFAT   ", 8) == 0 ||
      memcmp(s_sector + 82, "FAT32   ", 8) == 0 ||
      memcmp(s_sector + 54, "FAT1", 4) == 0) {
    SerialTinyUSB.println("  layout: no partition table");
    print_fs_type(s_sector);
    if (!check_vbr(s_sector, tuh_msc_get_block_count(dev_addr, 0))) {
      reject("not a valid FAT/exFAT volume");
      return true;
    }
    accept(dev_addr);
    return true;
  }

  // Otherwise treat as MBR: every partition must fit on the drive, then each
  // one's boot sector is checked in turn (partition_read_cb)
  memcpy(s_mbr, s_sector + 446, sizeof(s_mbr));
  bool used = false;
  for (uint8_t i = 0; i < 4; i++) {
    const uint8_t *pe = s_mbr + 16 * i;
    uint8_t const type = pe[4];
    uint32_t const start = tu_unaligned_read32(pe + 8);
    uint32_t const blocks = tu_unaligned_read32(pe + 12);
    if (type == 0) {
      continue;
    }
    used = true;
    SerialTinyUSB.printf("  layout: MBR, partition %u type 0x%02X at LBA %lu\r\n",
                         i + 1, type, (unsigned long)start);
    if (type == 0xEE) {
      reject("GPT disk (only MBR or no partition table is accepted)");
      return true;
    }
    if (start == 0 ||
        (uint64_t)start + blocks > tuh_msc_get_block_count(dev_addr, 0)) {
      reject("partition overlaps sector 0 or runs past the end of the drive");
      return true;
    }
  }
  if (!used) {
    reject("no partitions");
    return true;
  }
  read_next_partition(dev_addr, 0);
  return true;
}

void drive_check_begin(uint8_t dev_addr) {
  uint32_t const block_size = tuh_msc_get_block_size(dev_addr, 0);
  if (block_size == 0 || block_size > sizeof(s_sector)) {
    SerialTinyUSB.println("  unsupported block size, not reading");
    return;
  }
  tuh_msc_read10(dev_addr, 0, s_sector, 0, 1, sector0_read_cb, 0);
}
