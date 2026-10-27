# Changelog

## 2026-10-23

- Tested on hardware (16 KB MSC buffer + `main.cpp` split): iPhone transfer
  OK (1809 reads, no errors); drive-side speed test unchanged (32.8 MB/s at
  16 KB); Windows end-to-end 153.8 MB in 9.26 s = 16.6 MB/s (was 11.7 MB/s).
  Results added to README.
- Split `src/main.cpp` (583 → 182 lines) into separate files. Code moved
  as-is; no behavior change.
  - `config.h`: `BRINGUP_RAMDISK` / `BRINGUP_WRITABLE_RAMDISK` defaults.
  - `speed_test.cpp/.h`: drive read speed test (`b` command).
  - `device_side.cpp/.h`: phone side: `usb_msc`, RAM test disk, read-only
    passthrough, write-refuse callbacks.
  - `host_side.cpp/.h`: flash drive side: `USBHost`, drive identification
    log, TinyUSB host callbacks.
  - `main.cpp`: `setup()`, `device_connection_task()`, `loop()`.
- Only glue was added: headers with `extern` declarations, `#include`s, and
  `static` removed from items used across files. The speed test's anonymous
  struct was named `BenchState` so it could be declared in a header.
- `DISK_BLOCK_NUM` / `DISK_BLOCK_SIZE` moved to `device_side.h` (used by
  both `setup()` and `ramdisk.h`).
- Extracted `lib.zip` into `lib/` so the project builds in place.
- Both envs build; RAM use unchanged from before the split. Not yet tested on
  hardware.

## 2026-10-22

- `platformio.ini`: added `-DCFG_TUD_MSC_EP_BUFSIZE=16384` (MSC device
  buffer 4 KB → 16 KB, the maximum a single qTD transfer allows). Applies to
  both envs. Not yet tested on hardware.
