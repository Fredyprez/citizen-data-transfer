
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "device_side.h"
#include "host_side.h"

Adafruit_USBD_MSC usb_msc;

// Device-side (dis)connect requests, acted on from loop()
volatile bool s_reenumerate = false;
volatile uint32_t s_last_io_ms = 0; // last phone/PC read, for the LED

#if BRINGUP_RAMDISK
//--------------------------------------------------------------------+
// Device side: 8 KB RAM test disk (diagnostic builds only)
//--------------------------------------------------------------------+

#include "ramdisk.h" // FAT12 image with README.TXT (Adafruit msc_ramdisk)

int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  memcpy(buffer, msc_disk[lba], bufsize);
  return (int32_t)bufsize;
}

#if BRINGUP_WRITABLE_RAMDISK
// Accepts writes, to test whether a phone's trouble is caused by the
// read-only flag. Only this RAM disk is affected; the flash drive on the
// host port is never written in any build.
int32_t msc_write_cb(uint32_t lba, uint8_t *buffer, uint32_t bufsize) {
  memcpy(msc_disk[lba], buffer, bufsize);
  return (int32_t)bufsize;
}
bool msc_writable_cb(void) { return true; }
#endif

#else
//--------------------------------------------------------------------+
// Device side: READ-ONLY PASSTHROUGH of the flash drive
//
// Every READ(10) from the phone/PC becomes a READ(10) to the flash drive,
// straight into TinyUSB's device buffer (no copy). This is a prototype:
// the phone still parses the drive's own filesystem, which the final design
// replaces with a synthesized volume. Nothing is ever written to the drive.
//--------------------------------------------------------------------+
volatile bool s_pt_ready = false; // drive identified and presented
static volatile bool s_rd_done = false;
static volatile bool s_rd_ok = false;

static constexpr uint32_t kPassthroughTimeoutMs = 5000;

static bool pt_read_done_cb(uint8_t dev_addr,
                            const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  s_rd_ok = (cb_data->csw->status == 0);
  s_rd_done = true;
  return true;
}

// Runs inside tud_task(). Waiting here calls yield(), which keeps running
// tuh_task() (the port's separate re-entry guards allow that) so the drive
// read can complete, but never re-enters tud_task().
int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  uint32_t const t0 = millis();
  uint16_t const blocks = (uint16_t)(bufsize / 512);

  // Host MSC handles one command at a time; wait if it's busy (e.g. the
  // drive was just identified, or a speed test is running)
  s_rd_done = false;
  while (!tuh_msc_read10(s_drive_addr, 0, buffer, lba, blocks,
                         pt_read_done_cb, 0)) {
    if (!s_pt_ready || millis() - t0 > kPassthroughTimeoutMs) {
      return -1;
    }
    yield();
  }
  while (!s_rd_done) {
    if (!s_pt_ready || millis() - t0 > kPassthroughTimeoutMs) {
      return -1;
    }
    yield();
  }
  s_last_io_ms = millis();
  return s_rd_ok ? (int32_t)bufsize : -1;
}

// Called once the drive is identified: present it (or refuse it)
void passthrough_present(uint8_t dev_addr, uint32_t block_count,
                                uint32_t block_size) {
  (void)dev_addr;
  if (block_size != 512 || block_count == 0) {
    SerialTinyUSB.printf("[bridge] not presenting: block size %lu (only 512 "
                         "supported)\r\n",
                         (unsigned long)block_size);
    return;
  }
  usb_msc.setCapacity(block_count, 512);
  usb_msc.setUnitReady(true);
  s_pt_ready = true;
  s_reenumerate = true;
  SerialTinyUSB.println("[bridge] presenting drive to phone/PC, READ-ONLY");
}

void passthrough_withdraw(void) {
  if (!s_pt_ready) {
    return;
  }
  s_pt_ready = false;
  usb_msc.setUnitReady(false);
  s_reenumerate = true;
  SerialTinyUSB.println("[bridge] drive withdrawn");
}
#endif

#if !(BRINGUP_RAMDISK && BRINGUP_WRITABLE_RAMDISK)
// Refuse every write. Together with msc_writable_cb() below this is the
// two-layer write protection (S4.1): the SCSI write-protect bit tells the
// phone the medium is read-only, and any WRITE(10) that arrives anyway is
// rejected before it reaches this callback.
int32_t msc_write_cb(uint32_t lba, uint8_t *buffer, uint32_t bufsize) {
  (void)lba;
  (void)buffer;
  (void)bufsize;
  return -1;
}
bool msc_writable_cb(void) { return false; }
#endif

void msc_flush_cb(void) {}