// DIAGNOSTICS: drive read speed test (speed_test.h).
//
// Reads 16 MB per stage at each request size:
//   4 KB  = what a naive passthrough would do (one request per MSC chunk)
//   16 KB = the largest single read TinyUSB's EHCI host driver supports
//           (one qTD per transfer: 5 x 4 KB pages; see ehci.c TEENSY4 PORT)
// Each stage reads a different region of the drive, so the drive's own
// cache can't make later stages look faster.
#include "speed_test.h"
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "host_side.h"
#include "log.h"

namespace {

constexpr uint32_t kChunkBytes[] = {4096, 8192, 16384};
constexpr uint8_t kStages = sizeof(kChunkBytes) / sizeof(kChunkBytes[0]);
constexpr uint32_t kBytesPerStage = 16ul * 1024 * 1024;

// 4 KB aligned so a 16 KB read spans exactly 4 qTD pages
uint8_t s_buf[16384] __attribute__((aligned(4096)));

struct SpeedTest {
  bool active;
  uint8_t dev_addr;
  uint8_t stage;
  uint32_t block_size;
  uint32_t lba;
  uint32_t blocks_left;
  uint16_t blocks_per_read;
  uint32_t reads;
  uint32_t t_start_us;
};
SpeedTest s_test;
bool s_pending = false; // requested; starts once the serial monitor is open

bool read_cb(uint8_t dev_addr, const tuh_msc_complete_data_t *cb_data);

bool issue_read(void) {
  uint16_t const n =
      (uint16_t)min(s_test.blocks_left, (uint32_t)s_test.blocks_per_read);
  return tuh_msc_read10(s_test.dev_addr, 0, s_buf, s_test.lba, n, read_cb, n);
}

void start_stage(void) {
  uint32_t const block_count = tuh_msc_get_block_count(s_test.dev_addr, 0);
  uint32_t const stage_blocks = kBytesPerStage / s_test.block_size;

  s_test.blocks_per_read =
      (uint16_t)max(1ul, kChunkBytes[s_test.stage] / s_test.block_size);
  s_test.blocks_left = stage_blocks;
  s_test.lba = s_test.stage * stage_blocks;
  if (s_test.lba + stage_blocks > block_count) {
    s_test.lba = 0; // tiny drive: reuse the start (cache may flatter it)
  }
  if (stage_blocks > block_count) {
    LOG("[bench] drive too small for speed test\r\n");
    s_test.active = false;
    return;
  }
  s_test.reads = 0;
  s_test.t_start_us = micros();

  if (!issue_read()) {
    LOG("[bench] could not start read\r\n");
    s_test.active = false;
  }
}

void print_stage_result(void) {
  // bytes / microseconds = MB/s (decimal MB); x10 for 1 decimal
  uint32_t const elapsed_us = micros() - s_test.t_start_us;
  uint32_t const rate_x10 =
      (uint32_t)((uint64_t)kBytesPerStage * 10 / elapsed_us);
  LOG("[bench] %2lu KB requests: %lu.%lu MB/s  (%lu ms total, %lu reads, "
      "%lu us per request)\r\n",
      (unsigned long)(kChunkBytes[s_test.stage] / 1024),
      (unsigned long)(rate_x10 / 10), (unsigned long)(rate_x10 % 10),
      (unsigned long)(elapsed_us / 1000), (unsigned long)s_test.reads,
      (unsigned long)(elapsed_us / s_test.reads));
}

// Completion callback; TinyUSB ignores the return value (msc_host.c)
bool read_cb(uint8_t dev_addr, const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  if (!s_test.active) {
    return true; // drive removed mid-test
  }
  if (cb_data->csw->status != 0) {
    LOG("[bench] read FAILED at LBA %lu\r\n", (unsigned long)s_test.lba);
    s_test.active = false;
    return true;
  }

  uint16_t const n = (uint16_t)cb_data->user_arg;
  s_test.lba += n;
  s_test.blocks_left -= n;
  s_test.reads++;

  if (s_test.blocks_left) {
    if (!issue_read()) {
      LOG("[bench] could not issue next read\r\n");
      s_test.active = false;
    }
    return true;
  }

  print_stage_result();
  if (++s_test.stage < kStages) {
    start_stage();
  } else {
    LOG("[bench] done\r\n");
    s_test.active = false;
  }
  return true;
}

void start(uint8_t dev_addr) {
  uint32_t const block_size = tuh_msc_get_block_size(dev_addr, 0);
  if (block_size == 0 || block_size > kChunkBytes[0] ||
      (kChunkBytes[0] % block_size) != 0) {
    LOG("[bench] unsupported block size, skipping\r\n");
    return;
  }
  LOG("[bench] reading %lu MB per stage from the drive...\r\n",
      (unsigned long)(kBytesPerStage / (1024 * 1024)));
  s_test.dev_addr = dev_addr;
  s_test.block_size = block_size;
  s_test.stage = 0;
  s_test.active = true;
  start_stage();
}

} // namespace

void speed_test_request(void) { s_pending = true; }

void speed_test_task(void) {
  // Start only once someone is listening (DTR set), so the results are
  // never printed to nobody
  if (!s_pending || s_test.active || !SerialTinyUSB) {
    return;
  }
  s_pending = false;
  if (drive_addr()) {
    start(drive_addr());
  } else {
    LOG("[bench] no drive attached\r\n");
  }
}

bool speed_test_running(void) { return s_test.active; }

void speed_test_drive_removed(uint8_t dev_addr) {
  s_pending = false;
  if (s_test.active && s_test.dev_addr == dev_addr) {
    s_test.active = false;
    LOG("[bench] aborted: drive removed\r\n");
  }
}
