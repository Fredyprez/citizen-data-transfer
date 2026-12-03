// The drive reads behind the checks. Each read finishes in a TinyUSB
// callback, which starts the next read or decides. The parsing itself is in
// fs_parse.cpp.
//
//   drive_check_begin()   block size 512 and not empty, then read sector 0
//   sector0_read_cb()     FAT/exFAT boot sector here: check it, done.
//                         Otherwise an MBR: check every entry, then
//   partition_read_cb()   check each partition's boot sector in turn
//
// A failed read, GPT, a blank drive, or anything other than FAT/exFAT
// rejects the drive. A drive that refuses a read by stalling never finishes
// it (TinyUSB's host driver doesn't clear the stall), so drive_timeout_task()
// rejects that drive after 20 s instead.
//
// TinyUSB ignores the completion callbacks' return value (msc_host.c), so
// they all return true.
#include "drive_check.h"
#include "Adafruit_TinyUSB.h"
#include "config.h"
#include "disk.h"
#include "fs_parse.h"
#include "host_side.h"
#include "log.h"

namespace {

// DMA target for sector reads; default placement is DTCM (uncached)
uint8_t s_sector[kBlockSize] __attribute__((aligned(32)));
// The MBR's partition table, kept while each partition is checked
uint8_t s_mbr[kMbrTableSize];

bool partition_read_cb(uint8_t dev_addr,
                       const tuh_msc_complete_data_t *cb_data);

void log_fs_type(const uint8_t *vbr) {
  LOG("  filesystem: %s\r\n", fs_name(fs_detect(vbr)));
}

// Every check passed: show the drive to the phone/PC
void accept(uint8_t dev_addr) {
  disk_present(dev_addr, tuh_msc_get_block_count(dev_addr, 0),
               tuh_msc_get_block_size(dev_addr, 0));
}

// Read the boot sector of the next used partition, from entry i (0-3) on.
// None left: every partition passed, so present the drive.
void read_next_partition(uint8_t dev_addr, uint8_t i) {
  for (; i < kMbrPartitions; i++) {
    MbrEntry const e = mbr_entry(s_mbr, i);
    if (e.type != kMbrTypeUnused && e.start != 0) {
      tuh_msc_read10(dev_addr, 0, s_sector, e.start, 1, partition_read_cb, i);
      return;
    }
  }
  accept(dev_addr);
}

bool partition_read_cb(uint8_t dev_addr,
                       const tuh_msc_complete_data_t *cb_data) {
  if (cb_data->csw->status != 0) {
    drive_reject("partition boot sector read failed");
    return true;
  }
  uint8_t const i = (uint8_t)cb_data->user_arg;
  log_fs_type(s_sector);
  if (!fs_check_vbr(s_sector, mbr_entry(s_mbr, i).blocks)) {
    drive_reject("partition is not a valid FAT/exFAT volume");
    return true;
  }
  read_next_partition(dev_addr, i + 1);
  return true;
}

// Every used MBR entry must be a non-GPT partition inside the drive. False
// (and the drive rejected) otherwise, or if there are none.
bool check_mbr(uint8_t dev_addr) {
  uint32_t const drive_blocks = tuh_msc_get_block_count(dev_addr, 0);
  bool used = false;
  for (uint8_t i = 0; i < kMbrPartitions; i++) {
    MbrEntry const e = mbr_entry(s_mbr, i);
    if (e.type == kMbrTypeUnused) {
      continue;
    }
    used = true;
    LOG("  layout: MBR, partition %u type 0x%02X at LBA %lu\r\n", i + 1,
        e.type, (unsigned long)e.start);
    if (e.type == kMbrTypeGptProtective) {
      drive_reject("GPT disk (only MBR or no partition table is accepted)");
      return false;
    }
    if (e.start == 0 || (uint64_t)e.start + e.blocks > drive_blocks) {
      drive_reject(
          "partition overlaps sector 0 or runs past the end of the drive");
      return false;
    }
  }
  if (!used) {
    drive_reject("no partitions");
    return false;
  }
  return true;
}

bool sector0_read_cb(uint8_t dev_addr,
                     const tuh_msc_complete_data_t *cb_data) {
  if (cb_data->csw->status != 0) {
    drive_reject("sector 0 read failed");
    return true;
  }
  if (!has_boot_signature(s_sector)) {
    drive_reject("sector 0 has no boot signature (blank/unformatted?)");
    return true;
  }

  // No partition table: sector 0 is itself the volume's boot sector
  if (fs_is_fat_or_exfat(fs_detect(s_sector))) {
    LOG("  layout: no partition table\r\n");
    log_fs_type(s_sector);
    if (!fs_check_vbr(s_sector, tuh_msc_get_block_count(dev_addr, 0))) {
      drive_reject("not a valid FAT/exFAT volume");
      return true;
    }
    accept(dev_addr);
    return true;
  }

  // Otherwise an MBR: check the table, then each partition's boot sector
  memcpy(s_mbr, s_sector + kMbrTableOffset, sizeof(s_mbr));
  if (check_mbr(dev_addr)) {
    read_next_partition(dev_addr, 0);
  }
  return true;
}

} // namespace

void drive_check_begin(uint8_t dev_addr) {
  if (tuh_msc_get_block_size(dev_addr, 0) != kBlockSize ||
      tuh_msc_get_block_count(dev_addr, 0) == 0) {
    drive_reject("block size is not 512 bytes, or the drive is empty");
    return;
  }
  tuh_msc_read10(dev_addr, 0, s_sector, 0, 1, sector0_read_cb, 0);
}
