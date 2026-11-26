#include "host_side.h"
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "addons.h"
#include "board.h"
#include "disk.h"
#include "drive_check.h"
#include "log.h"

namespace {

Adafruit_USBH_Host s_usb_host;

uint8_t s_drive_addr = 0; // 0 = no drive
bool s_drive_rejected = false;
uint32_t s_drive_mount_ms = 0;

scsi_inquiry_resp_t s_inquiry;

// Completion callback; TinyUSB ignores the return value (msc_host.c)
bool inquiry_cb(uint8_t dev_addr, const tuh_msc_complete_data_t *cb_data) {
  if (cb_data->csw->status != 0) {
    // Not rejected here: the drive is never checked, so drive_timeout_task()
    // rejects it after 20 s
    LOG("  SCSI inquiry FAILED\r\n");
    return true;
  }

  uint32_t const block_count = tuh_msc_get_block_count(dev_addr, 0);
  uint32_t const block_size = tuh_msc_get_block_size(dev_addr, 0);

  LOG("  vendor/product: %.8s %.16s rev %.4s\r\n", s_inquiry.vendor_id,
      s_inquiry.product_id, s_inquiry.product_rev);
  LOG("  capacity: %lu blocks x %lu bytes = %lu MB\r\n",
      (unsigned long)block_count, (unsigned long)block_size,
      (unsigned long)((uint64_t)block_count * block_size / (1024 * 1024)));

  // Presented to the phone/PC only if every check passes
  drive_check_begin(dev_addr);
  return true;
}

} // namespace

void host_begin(void) { s_usb_host.begin(kHostRhport); }

uint8_t drive_addr(void) { return s_drive_addr; }

uint32_t drive_mount_ms(void) { return s_drive_mount_ms; }

void drive_reject(const char *why) {
  LOG("  REJECTED: %s\r\n", why);
  s_drive_rejected = true;
}

bool drive_rejected(void) { return s_drive_rejected; }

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
    bool const malformed = p[0] < 2 || p + p[0] > end;
    bool const not_storage =
        !malformed && p[1] == TUSB_DESC_INTERFACE &&
        (p[0] < sizeof(tusb_desc_interface_t) ||
         ((tusb_desc_interface_t const *)p)->bInterfaceClass !=
             TUSB_CLASS_MSC);
    if (malformed || not_storage) {
      drive_reject("not plain mass storage (e.g. also a keyboard), or a "
                   "malformed descriptor list");
      return false;
    }
  }
  return true;
}

void tuh_mount_cb(uint8_t dev_addr) {
  uint16_t vid = 0, pid = 0;
  tuh_vid_pid_get(dev_addr, &vid, &pid);
  LOG("[host] device %u attached, VID %04X PID %04X\r\n", dev_addr, vid, pid);
}

void tuh_umount_cb(uint8_t dev_addr) {
  LOG("[host] device %u removed\r\n", dev_addr);
}

void tuh_msc_mount_cb(uint8_t dev_addr) {
  LOG("[host] mass storage mounted (addr %u)\r\n", dev_addr);
  s_drive_addr = dev_addr;
  s_drive_mount_ms = millis();
  tuh_msc_inquiry(dev_addr, 0, &s_inquiry, inquiry_cb, 0);
}

void tuh_msc_umount_cb(uint8_t dev_addr) {
  LOG("[host] mass storage unmounted (addr %u)\r\n", dev_addr);
  if (s_drive_addr == dev_addr) {
    disk_withdraw();
    s_drive_addr = 0;
  }
  addon_drive_removed(dev_addr);
}

} // extern "C"
