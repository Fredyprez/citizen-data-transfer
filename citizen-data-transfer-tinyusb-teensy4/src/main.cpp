// Evidence bridge prototype: READ-ONLY PASSTHROUGH (Teensy 4 TinyUSB port).
//
//   HOST (USB2, 5-pin header -> flash drive): identifies the drive (VID/PID,
//   SCSI inquiry, capacity, partition layout and filesystem type, all logged).
//
//   DEVICE (USB1, micro-USB -> phone/PC): presents that drive, block for
//   block, as a READ-ONLY drive, plus a USB serial port (SerialTinyUSB) for
//   the log. Every read from the phone becomes a read from the flash drive;
//   writes are refused and nothing is ever written to the flash drive.
//   The Teensy reconnects to the phone whenever the drive is plugged in or
//   removed, so the phone always sees the current drive.
//
// This is a stepping stone, not the final security design: the phone still
// parses the flash drive's own filesystem. The final design presents a
// synthesized volume instead.
//
// Serial monitor commands: b = drive read speed test (phone/PC reads may
// fail while it runs), l / c = SCSI command record from the previous / this
// power-up (see scsi_trace.h).
//
// LED: off = no power / no firmware,
//      solid from power-up with no drive attached = stuck in USB startup,
//      slow blink = running, no drive, fast blink = data being read,
//      solid = drive present and idle.
//
// Build with -DBRINGUP_RAMDISK=1 for the old 8 KB RAM test disk instead.

#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "scsi_trace.h"

// Device-side mode:
//   default            = PASSTHROUGH: the phone/PC sees the flash drive on the
//                        host port, block for block, read-only
//   BRINGUP_RAMDISK=1  = the old 8 KB FAT12 RAM test disk (diagnostics)
#ifndef BRINGUP_RAMDISK
#define BRINGUP_RAMDISK 0
#endif
#ifndef BRINGUP_WRITABLE_RAMDISK
#define BRINGUP_WRITABLE_RAMDISK 0
#endif

Adafruit_USBD_MSC usb_msc;
Adafruit_USBH_Host USBHost;

static constexpr uint8_t kLedPin = 13;
static constexpr uint8_t kHostRhport = 1;
static constexpr uint8_t kDeviceRhport = 0;

//--------------------------------------------------------------------+
// Host side state
//--------------------------------------------------------------------+
static volatile uint8_t s_drive_addr = 0; // 0 = no drive

static scsi_inquiry_resp_t s_inquiry;
// DMA target for sector reads; default placement is DTCM (uncached)
static uint8_t s_sector[4096] __attribute__((aligned(32)));

// Device-side (dis)connect requests, acted on from loop()
static volatile bool s_reenumerate = false;
static volatile uint32_t s_last_io_ms = 0; // last phone/PC read, for the LED

#if BRINGUP_RAMDISK
//--------------------------------------------------------------------+
// Device side: 8 KB RAM test disk (diagnostic builds only)
//--------------------------------------------------------------------+
#define DISK_BLOCK_NUM  16
#define DISK_BLOCK_SIZE 512
#include "ramdisk.h" // FAT12 image with README.TXT (Adafruit msc_ramdisk)

static int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  memcpy(buffer, msc_disk[lba], bufsize);
  return (int32_t)bufsize;
}

#if BRINGUP_WRITABLE_RAMDISK
// Accepts writes, to test whether a phone's trouble is caused by the
// read-only flag. Only this RAM disk is affected; the flash drive on the
// host port is never written in any build.
static int32_t msc_write_cb(uint32_t lba, uint8_t *buffer, uint32_t bufsize) {
  memcpy(msc_disk[lba], buffer, bufsize);
  return (int32_t)bufsize;
}
static bool msc_writable_cb(void) { return true; }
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
static volatile bool s_pt_ready = false; // drive identified and presented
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
static int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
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
static void passthrough_present(uint8_t dev_addr, uint32_t block_count,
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

static void passthrough_withdraw(void) {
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
static int32_t msc_write_cb(uint32_t lba, uint8_t *buffer, uint32_t bufsize) {
  (void)lba;
  (void)buffer;
  (void)bufsize;
  return -1;
}
static bool msc_writable_cb(void) { return false; }
#endif

static void msc_flush_cb(void) {}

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

static volatile bool s_bench_pending = false; // run when serial is open

static struct {
  volatile bool active;
  uint8_t dev_addr;
  uint8_t stage;
  uint32_t block_size;
  uint32_t lba;
  uint32_t blocks_left;
  uint16_t blocks_per_read;
  uint32_t reads;
  uint32_t t_start_us;
} s_bench;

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

static void bench_begin(uint8_t dev_addr) {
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

//--------------------------------------------------------------------+
// Arduino entry points
//--------------------------------------------------------------------+
void setup() {
  // LED on before any USB code runs. If it then never starts blinking (with
  // no drive attached), startup is stuck inside USB initialization. If it
  // never lights at all, the board has no power or no firmware.
  pinMode(kLedPin, OUTPUT);
  digitalWrite(kLedPin, HIGH);

  // Load last session's SCSI command record before this one starts
  scsi_trace_begin();

  // Device on USB1. begin() resets the descriptor tables and adds
  // SerialTinyUSB, so strings and extra interfaces must come after it.
  // Nothing enumerates until yield() first runs tud_task() after setup().
  TinyUSBDevice.begin(kDeviceRhport);
  TinyUSBDevice.setManufacturerDescriptor("USF CIS4910 Group 4");
  TinyUSBDevice.setProductDescriptor("Evidence Bridge bring-up");

#if BRINGUP_RAMDISK
  usb_msc.setID("USF-G4", "Bridge Bring-up", "0.1");
  usb_msc.setCapacity(DISK_BLOCK_NUM, DISK_BLOCK_SIZE);
  usb_msc.setUnitReady(true);
#else
  usb_msc.setID("USF-G4", "Evidence Bridge", "0.2");
  usb_msc.setCapacity(1, 512); // placeholder until a drive is identified
  usb_msc.setUnitReady(false); // "no medium" until then
#endif
  usb_msc.setReadWriteCallback(msc_read_cb, msc_write_cb, msc_flush_cb);
  usb_msc.setWritableCallback(msc_writable_cb);
  usb_msc.begin();

#if !BRINGUP_RAMDISK
  // Don't appear to the phone yet: give a drive that's already plugged in
  // ~3 s to be identified, so the phone sees it from the first connection.
  TinyUSBDevice.detach();
#endif

  // Host on USB2 (turns on the Teensy 4.1 host-port 5V)
  USBHost.begin(kHostRhport);
}

// Connect to the phone/PC once a drive is ready (or after a timeout), and
// reconnect whenever the drive changes. Phones don't necessarily poll for a
// medium change (the iPhone trace showed no polling at all), so a fresh
// connection is the reliable way to show them a new drive.
static void device_connection_task(void) {
#if !BRINGUP_RAMDISK
  static bool attached = false;
  static constexpr uint32_t kAttachDeadlineMs = 3000;

  if (!attached) {
    if (s_pt_ready || millis() > kAttachDeadlineMs) {
      s_reenumerate = false;
      TinyUSBDevice.attach();
      attached = true;
    }
    return;
  }
  if (s_reenumerate) {
    s_reenumerate = false;
    TinyUSBDevice.detach();
    delay(50); // long enough for the host to see a disconnect
    TinyUSBDevice.attach();
  }
#endif
}

void loop() {
  static uint32_t last_blink = 0;
  static uint32_t last_status = 0;
  static bool led = false;
  uint32_t const now = millis();

  device_connection_task();

  if (s_bench.active || (now - s_last_io_ms < 150 && s_last_io_ms != 0)) {
    if (now - last_blink >= 80) { // fast blink = transfer in progress
      last_blink = now;
      led = !led;
      digitalWrite(kLedPin, led);
    }
  } else if (s_drive_addr) {
    digitalWrite(kLedPin, HIGH);
  } else if (now - last_blink >= 500) {
    last_blink = now;
    led = !led;
    digitalWrite(kLedPin, led);
  }

  if (now - last_status >= 5000) {
    last_status = now;
    SerialTinyUSB.printf("[status] device %s (%s speed), drive %s%s\r\n",
                         TinyUSBDevice.mounted() ? "mounted" : "not mounted",
                         tud_speed_get() == TUSB_SPEED_HIGH ? "high" : "full",
                         s_drive_addr ? "present" : "none",
#if BRINGUP_RAMDISK
                         ", serving RAM test disk"
#else
                         s_pt_ready ? ", serving it READ-ONLY" : ""
#endif
    );
  }
  scsi_trace_task();

  // Serial monitor commands:
  //   b = re-run the speed test
  //   l = SCSI commands from the PREVIOUS power-up (e.g. the phone)
  //   c = SCSI commands from this power-up
  while (SerialTinyUSB.available()) {
    switch (SerialTinyUSB.read()) {
    case 'b':
      s_bench_pending = true;
      break;
    case 'l':
      scsi_trace_print_previous(SerialTinyUSB);
      break;
    case 'c':
      scsi_trace_print_current(SerialTinyUSB);
      break;
    default:
      break;
    }
  }

  // Start the speed test only once someone is listening (DTR set)
  if (s_bench_pending && !s_bench.active && SerialTinyUSB) {
    s_bench_pending = false;
    if (s_drive_addr) {
      bench_begin(s_drive_addr);
    } else {
      SerialTinyUSB.println("[bench] no drive attached");
    }
  }

  // No TinyUSBDevice.task()/USBHost.task() here: the Teensy 4 port runs
  // both from yield(), which Teensy calls after every loop().
}
