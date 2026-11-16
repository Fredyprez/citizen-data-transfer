
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "speed_test.h"
BenchState s_bench;
//--------------------------------------------------------------------+
// Host read speed test
//
// Starts automatically once per drive, as soon as a serial monitor is open
// (so the results are never printed to nobody). Type 'b' in the serial
// monitor to run it again. Reads the same amount of data at several request
// sizes, to show how much the per-request overhead costs:
//   4 KB  = what a naive passthrough would do (one request per MSC chunk)
//   16 KB = the largest single read TinyUSB's EHCI host driver supports
//           (one qTD per transfer: 5 x 4 KB pages; see ehci.c TEENSY4 PORT)
// Each stage reads a different region of the drive, so the drive's own
// cache can't make later stages look faster. Read-only: nothing is written.
//--------------------------------------------------------------------+
static constexpr uint32_t kBenchChunkBytes[] = {4096, 8192, 16384};
static constexpr uint8_t kBenchStages =
    sizeof(kBenchChunkBytes) / sizeof(kBenchChunkBytes[0]);
static constexpr uint32_t kBenchBytesPerStage = 16ul * 1024 * 1024;

// 4 KB aligned so a 16 KB read spans exactly 4 qTD pages
static uint8_t s_bench_buf[16384] __attribute__((aligned(4096)));

volatile bool s_bench_pending = false; // run when serial is open


static bool bench_read_cb(uint8_t dev_addr,
                          const tuh_msc_complete_data_t *cb_data);

static bool bench_issue_read(void) {
  uint16_t const n = (uint16_t)min(s_bench.blocks_left,
                                   (uint32_t)s_bench.blocks_per_read);
  return tuh_msc_read10(s_bench.dev_addr, 0, s_bench_buf, s_bench.lba, n,
                        bench_read_cb, n);
}

static void bench_start_stage(void) {
  uint32_t const block_count = tuh_msc_get_block_count(s_bench.dev_addr, 0);
  uint32_t const stage_blocks = kBenchBytesPerStage / s_bench.block_size;

  s_bench.blocks_per_read =
      (uint16_t)max(1ul, kBenchChunkBytes[s_bench.stage] / s_bench.block_size);
  s_bench.blocks_left = stage_blocks;
  s_bench.lba = s_bench.stage * stage_blocks;
  if (s_bench.lba + stage_blocks > block_count) {
    s_bench.lba = 0; // tiny drive: reuse the start (cache may flatter it)
  }
  if (stage_blocks > block_count) {
    SerialTinyUSB.println("[bench] drive too small for speed test");
    s_bench.active = false;
    return;
  }
  s_bench.reads = 0;
  s_bench.t_start_us = micros();

  if (!bench_issue_read()) {
    SerialTinyUSB.println("[bench] could not start read");
    s_bench.active = false;
  }
}

static bool bench_read_cb(uint8_t dev_addr,
                          const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  if (!s_bench.active) {
    return false; // drive removed mid-test
  }
  if (cb_data->csw->status != 0) {
    SerialTinyUSB.printf("[bench] read FAILED at LBA %lu\r\n",
                         (unsigned long)s_bench.lba);
    s_bench.active = false;
    return false;
  }

  uint16_t const n = (uint16_t)cb_data->user_arg;
  s_bench.lba += n;
  s_bench.blocks_left -= n;
  s_bench.reads++;

  if (s_bench.blocks_left) {
    if (!bench_issue_read()) {
      SerialTinyUSB.println("[bench] could not issue next read");
      s_bench.active = false;
    }
    return true;
  }

  // Stage done. bytes / microseconds = MB/s (decimal MB); x10 for 1 decimal
  uint32_t const elapsed_us = micros() - s_bench.t_start_us;
  uint32_t const rate_x10 =
      (uint32_t)((uint64_t)kBenchBytesPerStage * 10 / elapsed_us);
  SerialTinyUSB.printf(
      "[bench] %2lu KB requests: %lu.%lu MB/s  (%lu ms total, %lu reads, "
      "%lu us per request)\r\n",
      (unsigned long)(kBenchChunkBytes[s_bench.stage] / 1024),
      (unsigned long)(rate_x10 / 10), (unsigned long)(rate_x10 % 10),
      (unsigned long)(elapsed_us / 1000), (unsigned long)s_bench.reads,
      (unsigned long)(elapsed_us / s_bench.reads));

  if (++s_bench.stage < kBenchStages) {
    bench_start_stage();
  } else {
    SerialTinyUSB.println("[bench] done");
    s_bench.active = false;
  }
  return true;
}

void bench_begin(uint8_t dev_addr) {
  uint32_t const block_size = tuh_msc_get_block_size(dev_addr, 0);
  if (block_size == 0 || block_size > kBenchChunkBytes[0] ||
      (kBenchChunkBytes[0] % block_size) != 0) {
    SerialTinyUSB.println("[bench] unsupported block size, skipping");
    return;
  }
  SerialTinyUSB.printf("[bench] reading %lu MB per stage from the drive...\r\n",
                       (unsigned long)(kBenchBytesPerStage / (1024 * 1024)));
  s_bench.dev_addr = dev_addr;
  s_bench.block_size = block_size;
  s_bench.stage = 0;
  s_bench.active = true;
  bench_start_stage();
}