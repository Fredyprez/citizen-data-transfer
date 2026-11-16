
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "config.h"
#include "host_side.h"
#include "device_side.h"
#include "drive_check.h"
#include "speed_test.h"

Adafruit_USBH_Host USBHost;

//--------------------------------------------------------------------+
// Host side state
//--------------------------------------------------------------------+
volatile uint8_t s_drive_addr = 0; // 0 = no drive
volatile bool s_drive_rejected = false; // not plain storage, or malformed

static scsi_inquiry_resp_t s_inquiry;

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

  // Presented to the phone/PC only if every check passes
  drive_check_begin(dev_addr);
  return true;
}

// TinyUSB host callbacks (C linkage, called from tuh_task() inside yield())
extern "C" {

// TinyUSB runs BKPT on a failed check when a debugger is attached. The Teensy
// bootloader chip counts as one, so the CPU halted and the bootloader took
// over: rejecting a HID device did this (usbh.c finds no next
// configuration). A hostile drive could force the bridge into its
// bootloader. Failed checks now just return an error.
void tusb_no_halt(void) {}

// Called with the device's interface list before it is set up. Anything
// other than mass storage (e.g. a keyboard), or a malformed list: reject it.
// Returning false stops TinyUSB setting it up, so its storage never mounts.
bool tuh_enum_descriptor_configuration_cb(
    uint8_t, uint8_t, const tusb_desc_configuration_t *desc_config) {
  uint8_t const *p = (uint8_t const *)desc_config;
  uint8_t const *end = p + tu_le16toh(desc_config->wTotalLength);
  for (; p < end; p += p[0]) {
    if (p[0] < 2 || p + p[0] > end ||
        (p[1] == TUSB_DESC_INTERFACE &&
         (p[0] < sizeof(tusb_desc_interface_t) ||
          ((tusb_desc_interface_t const *)p)->bInterfaceClass != TUSB_CLASS_MSC))) {
      s_drive_rejected = true;
      return false;
    }
  }
  return true;
}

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