// READ-ONLY PASSTHROUGH of the flash drive (disk.h).
//
// Every READ(10) from the phone/PC is served from the flash drive, read
// ahead in 16 KB pieces: the drive reads the next piece while the current
// one goes to the phone. The phone still parses the drive's own file system
// (README, known limitations). Nothing is ever written to the drive.
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "addons.h"
#include "config.h"
#include "device_side.h"
#include "disk.h"
#include "host_side.h"
#include "log.h"

namespace {

bool s_presented = false;     // drive identified and presented
uint32_t s_block_count = 0;   // size of the presented drive, in blocks
uint32_t s_last_read_ms = 0;  // last phone/PC read, for the LED

// A drive read (or the drive checks) taking longer than this: the drive is
// rejected. Below the phone's own 30 s command timeout, above a hard
// drive's spin-up (REFERENCES §9).
constexpr uint32_t kDriveTimeoutMs = 20000;

// Read-ahead buffer: while TinyUSB sends one piece to the phone, the drive
// reads the next piece into here. One piece = 16 KB = 32 blocks.
// Default placement is DTCM (uncached), so the drive can write it directly.
constexpr uint16_t kAheadBlocks = CFG_TUD_MSC_EP_BUFSIZE / kBlockSize;
uint8_t s_ahead[CFG_TUD_MSC_EP_BUFSIZE] __attribute__((aligned(32)));
enum AheadState : uint8_t {
  kAheadEmpty,   // nothing useful in the buffer
  kAheadFilling, // the drive is reading into it now
  kAheadReady,   // holds s_ahead_blocks blocks, starting at s_ahead_lba
};
AheadState s_ahead_state = kAheadEmpty;
uint32_t s_ahead_lba = 0;
uint16_t s_ahead_blocks = 0;
uint32_t s_ahead_start_ms = 0; // when the current drive read started

// The phone read that is waiting for the buffer to fill (only one at a time)
bool s_waiting = false;
void *s_wait_buf = nullptr;
uint32_t s_wait_lba = 0;
uint16_t s_wait_blocks = 0;

bool ahead_done_cb(uint8_t dev_addr, const tuh_msc_complete_data_t *cb_data);

// True if the buffer covers all of these blocks
bool ahead_has(uint32_t lba, uint16_t blocks) {
  return lba >= s_ahead_lba && lba + blocks <= s_ahead_lba + s_ahead_blocks;
}

// Start the drive reading one piece, beginning at lba, into the buffer.
// False if the drive is busy or lba is past the end of the drive.
bool ahead_start(uint32_t lba) {
  if (lba >= s_block_count) {
    return false;
  }
  uint32_t const left = s_block_count - lba;
  uint16_t const blocks = left < kAheadBlocks ? (uint16_t)left : kAheadBlocks;
  if (!tuh_msc_read10(drive_addr(), 0, s_ahead, lba, blocks, ahead_done_cb,
                      0)) {
    return false;
  }
  s_ahead_lba = lba;
  s_ahead_blocks = blocks;
  s_ahead_state = kAheadFilling;
  s_ahead_start_ms = millis();
  return true;
}

// Copy blocks from the buffer into TinyUSB's buffer (dst) for the phone.
// Once the phone has taken the last blocks in the buffer, start reading the
// next piece.
void copy_to_phone(void *dst, uint32_t lba, uint16_t blocks) {
  memcpy(dst, s_ahead + (lba - s_ahead_lba) * kBlockSize,
         (uint32_t)blocks * kBlockSize);
  s_last_read_ms = millis();

  uint32_t const end = s_ahead_lba + s_ahead_blocks;
  if (lba + blocks == end) {
    s_ahead_state = kAheadEmpty;
    if (!addon_drive_busy()) { // stay out of an add-on's way
      ahead_start(end);
    }
  }
}

// Drive side (runs in tuh_task()): the drive has finished filling the
// buffer. TinyUSB ignores the return value (msc_host.c).
bool ahead_done_cb(uint8_t dev_addr, const tuh_msc_complete_data_t *cb_data) {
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
  tud_msc_async_io_done((int32_t)(s_wait_blocks * kBlockSize), false);
  return true;
}

} // namespace

void disk_begin(void) {
  usb_msc.setCapacity(1, kBlockSize); // placeholder until a drive is presented
  usb_msc.setUnitReady(false);        // "no medium" until then
}

// Phone side (runs in tud_task()): called for each piece of a phone read.
// Never waits:
//   already in the buffer  -> copy it and answer now
//   being read into it now -> answer when it arrives (ahead_done_cb())
//   drive busy             -> TinyUSB asks again later
//   otherwise              -> start reading it, answer when it arrives
int32_t disk_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  uint16_t const blocks = (uint16_t)(bufsize / kBlockSize);
  // TinyUSB doesn't check the phone's LBA against the capacity
  if (!s_presented || lba >= s_block_count ||
      blocks > s_block_count - lba) {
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
    return TUD_MSC_RET_BUSY; // drive busy (drive identification, an add-on)
  }
  s_waiting = true;
  s_wait_buf = buffer;
  s_wait_lba = lba;
  s_wait_blocks = blocks;
  return TUD_MSC_RET_ASYNC;
}

void disk_present(uint8_t dev_addr, uint32_t block_count,
                  uint32_t block_size) {
  (void)dev_addr;
  // drive_check_begin() already rejects these; kept so a later change to the
  // checks can't present an unsupported drive
  if (block_size != kBlockSize || block_count == 0) {
    drive_reject("block size is not 512 bytes, or the drive is empty");
    return;
  }
  usb_msc.setCapacity(block_count, kBlockSize);
  usb_msc.setUnitReady(true);
  s_block_count = block_count;
  s_ahead_state = kAheadEmpty;
  s_presented = true;
  LOG("[bridge] presenting drive to phone/PC, READ-ONLY\r\n");
}

void disk_withdraw(void) {
  if (!s_presented) {
    return;
  }
  s_presented = false;
  usb_msc.setUnitReady(false);
  s_ahead_state = kAheadEmpty;
  // Drive gone mid-read: fail that read, or TinyUSB waits on it forever
  if (s_waiting) {
    s_waiting = false;
    tud_msc_async_io_done(-1, false);
  }
  LOG("[bridge] drive withdrawn\r\n");
}

bool disk_presented(void) { return s_presented; }

uint32_t disk_last_read_ms(void) { return s_last_read_ms; }

// Rejecting cuts the drive's power, which ends the stuck read (the phone's
// read fails in disk_withdraw()) and disconnects the phone.
void drive_timeout_task(void) {
  if (drive_rejected() || !drive_addr()) {
    return;
  }
  uint32_t const now = millis();
  bool const read_stuck = s_ahead_state == kAheadFilling &&
                          now - s_ahead_start_ms > kDriveTimeoutMs;
  bool const checks_stuck =
      !s_presented && now - drive_mount_ms() > kDriveTimeoutMs;
  if (read_stuck || checks_stuck) {
    drive_reject("drive stopped answering");
  }
}

// Refuse every write. Together with disk_writable_cb() below this is the
// two-layer write protection (S4.1): the SCSI write-protect bit tells the
// phone the medium is read-only, and any WRITE(10) that arrives anyway is
// rejected before it reaches this callback.
int32_t disk_write_cb(uint32_t lba, uint8_t *buffer, uint32_t bufsize) {
  (void)lba;
  (void)buffer;
  (void)bufsize;
  return -1;
}

bool disk_writable_cb(void) { return false; }
