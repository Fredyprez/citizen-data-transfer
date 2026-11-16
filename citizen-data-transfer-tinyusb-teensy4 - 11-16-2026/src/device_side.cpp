
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "device_side.h"
#include "host_side.h"
#include "speed_test.h"

Adafruit_USBD_MSC usb_msc;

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
// Every READ(10) from the phone/PC is served from the flash drive, read
// ahead in 16 KB pieces: the drive reads the next piece while the current
// one goes to the phone. This is a prototype:
// the phone still parses the drive's own filesystem, which the final design
// replaces with a synthesized volume. Nothing is ever written to the drive.
//--------------------------------------------------------------------+
volatile bool s_pt_ready = false; // drive identified and presented
static uint32_t s_block_count = 0; // size of the presented drive, in blocks

static constexpr uint32_t kPassthroughTimeoutMs = 5000;

// Read-ahead buffer: while TinyUSB sends one piece to the phone, the drive
// reads the next piece into here. One piece = 16 KB = 32 blocks.
// Default placement is DTCM (uncached), so the drive can write it directly.
static constexpr uint16_t kAheadBlocks = CFG_TUD_MSC_EP_BUFSIZE / 512;
static uint8_t s_ahead[CFG_TUD_MSC_EP_BUFSIZE] __attribute__((aligned(32)));
enum AheadState : uint8_t {
  kAheadEmpty,   // nothing useful in the buffer
  kAheadFilling, // the drive is reading into it now
  kAheadReady,   // holds s_ahead_blocks blocks, starting at s_ahead_lba
};
static AheadState s_ahead_state = kAheadEmpty;
static uint32_t s_ahead_lba = 0;
static uint16_t s_ahead_blocks = 0;

// The phone read that is waiting for the buffer to fill (only one at a time)
static bool s_waiting = false;
static void *s_wait_buf = nullptr;
static uint32_t s_wait_lba = 0;
static uint16_t s_wait_blocks = 0;

static bool ahead_done_cb(uint8_t dev_addr,
                          const tuh_msc_complete_data_t *cb_data);

// True if the buffer covers all of these blocks
static bool ahead_has(uint32_t lba, uint16_t blocks) {
  return lba >= s_ahead_lba && lba + blocks <= s_ahead_lba + s_ahead_blocks;
}

// Start the drive reading one piece, beginning at lba, into the buffer.
// False if the drive is busy or lba is past the end of the drive.
static bool ahead_start(uint32_t lba) {
  if (lba >= s_block_count) {
    return false;
  }
  uint32_t const left = s_block_count - lba;
  uint16_t const blocks = left < kAheadBlocks ? (uint16_t)left : kAheadBlocks;
  if (!tuh_msc_read10(s_drive_addr, 0, s_ahead, lba, blocks, ahead_done_cb,
                      0)) {
    return false;
  }
  s_ahead_lba = lba;
  s_ahead_blocks = blocks;
  s_ahead_state = kAheadFilling;
  return true;
}

// Copy blocks from the buffer into TinyUSB's buffer (dst) for the phone.
// Once the phone has taken the last blocks in the buffer, start reading the
// next piece.
static void copy_to_phone(void *dst, uint32_t lba, uint16_t blocks) {
  memcpy(dst, s_ahead + (lba - s_ahead_lba) * 512, (uint32_t)blocks * 512);
  s_last_io_ms = millis();

  uint32_t const end = s_ahead_lba + s_ahead_blocks;
  if (lba + blocks == end) {
    s_ahead_state = kAheadEmpty;
    if (!s_bench.active) { // stay out of the speed test's way
      ahead_start(end);
    }
  }
}

// Drive side (runs in tuh_task()): the drive has finished filling the buffer
static bool ahead_done_cb(uint8_t dev_addr,
                          const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  if (s_ahead_state != kAheadFilling) {
    return true; // drive was withdrawn meanwhile
  }
  bool const ok = (cb_data->csw->status == 0);
  s_ahead_state = ok ? kAheadReady : kAheadEmpty;
  if (!s_waiting) {
    return true; // read ahead; the phone hasn't asked for it yet
  }
  s_waiting = false;
  if (!ok) {
    tud_msc_async_io_done(-1, false); // TinyUSB reports the error
    return true;
  }
  copy_to_phone(s_wait_buf, s_wait_lba, s_wait_blocks);
  // TinyUSB now sends the data to the phone
  tud_msc_async_io_done((int32_t)s_wait_blocks * 512, false);
  return true;
}

// Phone side (runs in tud_task()): called for each piece of a phone read.
// Never waits:
//   already in the buffer  -> copy it and answer now
//   being read into it now -> answer when it arrives (ahead_done_cb())
//   drive busy             -> TinyUSB asks again later
//   otherwise              -> start reading it, answer when it arrives
int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  uint16_t const blocks = (uint16_t)(bufsize / 512);
  // TinyUSB doesn't check the phone's LBA against the capacity
  if (!s_pt_ready || lba >= s_block_count || blocks > s_block_count - lba) {
    return -1;
  }
  bool const in_buffer = ahead_has(lba, blocks);

  if (s_ahead_state == kAheadReady && in_buffer) {
    copy_to_phone(buffer, lba, blocks);
    return (int32_t)bufsize;
  }
  if (s_ahead_state == kAheadFilling && !in_buffer) {
    return TUD_MSC_RET_BUSY; // drive is reading a piece the phone didn't want
  }
  if (s_ahead_state != kAheadFilling && !ahead_start(lba)) {
    return TUD_MSC_RET_BUSY; // drive busy (speed test, drive identification)
  }
  s_waiting = true;
  s_wait_buf = buffer;
  s_wait_lba = lba;
  s_wait_blocks = blocks;
  return TUD_MSC_RET_ASYNC;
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
  s_block_count = block_count;
  s_ahead_state = kAheadEmpty;
  s_pt_ready = true;
  SerialTinyUSB.println("[bridge] presenting drive to phone/PC, READ-ONLY");
}

void passthrough_withdraw(void) {
  if (!s_pt_ready) {
    return;
  }
  s_pt_ready = false;
  usb_msc.setUnitReady(false);
  s_ahead_state = kAheadEmpty;
  // Drive gone mid-read: fail that read, or TinyUSB waits on it forever
  if (s_waiting) {
    s_waiting = false;
    tud_msc_async_io_done(-1, false);
  }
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