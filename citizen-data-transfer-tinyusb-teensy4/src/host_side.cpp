
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "config.h"
#include "host_side.h"
#include "device_side.h"
#include "speed_test.h"

Adafruit_USBH_Host USBHost;

//--------------------------------------------------------------------+
// Host side state
//--------------------------------------------------------------------+
volatile uint8_t s_drive_addr = 0; // 0 = no drive

static scsi_inquiry_resp_t s_inquiry;
// DMA target for sector reads; default placement is DTCM (uncached)
static uint8_t s_sector[4096] __attribute__((aligned(32)));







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
                              const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  if (cb_data->csw->status != 0) {
    SerialTinyUSB.println("  partition boot sector read FAILED");
    return false;
  }
  print_fs_type(s_sector);
  return true;
}

static bool sector0_read_cb(uint8_t dev_addr,
                            const tuh_msc_complete_data_t *cb_data) {
  if (cb_data->csw->status != 0) {
    SerialTinyUSB.println("  sector 0 read FAILED");
    return false;
  }
  if (s_sector[510] != 0x55 || s_sector[511] != 0xAA) {
    SerialTinyUSB.println("  sector 0: no boot signature (blank/unformatted?)");
    return true;
  }

  // Superfloppy: sector 0 is itself the volume boot record
  if (memcmp(s_sector + 3, "EXFAT   ", 8) == 0 ||
      memcmp(s_sector + 82, "FAT32   ", 8) == 0 ||
      memcmp(s_sector + 54, "FAT1", 4) == 0) {
    SerialTinyUSB.println("  layout: no partition table");
    print_fs_type(s_sector);
    return true;
  }

  // Otherwise treat as MBR; follow partition entry 1
  const uint8_t *pe = s_sector + 446;
  uint8_t const type = pe[4];
  uint32_t const start = (uint32_t)pe[8] | ((uint32_t)pe[9] << 8) |
                         ((uint32_t)pe[10] << 16) | ((uint32_t)pe[11] << 24);
  SerialTinyUSB.printf("  layout: MBR, partition 1 type 0x%02X at LBA %lu\r\n",
                       type, (unsigned long)start);
  if (type == 0xEE) {
    SerialTinyUSB.println("  (GPT disk -- GPT parsing not in this test)");
    return true;
  }
  if (type != 0 && start != 0) {
    tuh_msc_read10(dev_addr, 0, s_sector, start, 1, partition_read_cb, 0);
  }
  return true;
}

static bool inquiry_cb(uint8_t dev_addr,
                       const tuh_msc_complete_data_t *cb_data) {
  if (cb_data->csw->status != 0) {
    SerialTinyUSB.println("  SCSI inquiry FAILED");
    return false;
  }

  uint32_t const block_count = tuh_msc_get_block_count(dev_addr, 0);
  uint32_t const block_size = tuh_msc_get_block_size(dev_addr, 0);

  SerialTinyUSB.printf("  vendor/product: %.8s %.16s rev %.4s\r\n",
                       s_inquiry.vendor_id, s_inquiry.product_id,
                       s_inquiry.product_rev);
  SerialTinyUSB.printf("  capacity: %lu blocks x %lu bytes = %lu MB\r\n",
                       (unsigned long)block_count, (unsigned long)block_size,
                       (unsigned long)((uint64_t)block_count * block_size /
                                       (1024 * 1024)));

#if !BRINGUP_RAMDISK
  passthrough_present(dev_addr, block_count, block_size);
#endif

  if (block_size == 0 || block_size > sizeof(s_sector)) {
    SerialTinyUSB.println("  unsupported block size, not reading");
    return true;
  }
  // Log the partition layout / filesystem type (informational only)
  tuh_msc_read10(dev_addr, 0, s_sector, 0, 1, sector0_read_cb, 0);
  return true;
}

// TinyUSB host callbacks (C linkage, called from tuh_task() inside yield())
extern "C" {

void tuh_mount_cb(uint8_t dev_addr) {
  uint16_t vid = 0, pid = 0;
  tuh_vid_pid_get(dev_addr, &vid, &pid);
  SerialTinyUSB.printf("[host] device %u attached, VID %04X PID %04X\r\n",
                       dev_addr, vid, pid);
}

void tuh_umount_cb(uint8_t dev_addr) {
  SerialTinyUSB.printf("[host] device %u removed\r\n", dev_addr);
}

void tuh_msc_mount_cb(uint8_t dev_addr) {
  SerialTinyUSB.printf("[host] mass storage mounted (addr %u)\r\n", dev_addr);
  s_drive_addr = dev_addr;
  tuh_msc_inquiry(dev_addr, 0, &s_inquiry, inquiry_cb, 0);
}

void tuh_msc_umount_cb(uint8_t dev_addr) {
  SerialTinyUSB.printf("[host] mass storage unmounted (addr %u)\r\n",
                       dev_addr);
  if (s_drive_addr == dev_addr) {
#if !BRINGUP_RAMDISK
    passthrough_withdraw();
#endif
    s_drive_addr = 0;
  }
  s_bench_pending = false;
  if (s_bench.active && s_bench.dev_addr == dev_addr) {
    s_bench.active = false;
    SerialTinyUSB.println("[bench] aborted: drive removed");
  }
}

} // extern "C"