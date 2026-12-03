# Changelog

Full history: the `Diagnostic Build 1.3d` folder's CHANGELOG.md. Test log:
`TESTING.md` at the repository root.

## 2026-12-03: comments brought up to date (no firmware change)

- Comment-only edits in `src/drive_check.cpp`, `src/main.cpp`,
  `src/passthrough.cpp`, `tusb_config_teensy4.h`, and `platformio.ini`
  (status LED is `GPIO_B1_09`). Rebuilt: `firmware_ivt.bin` unchanged
  (`13bc33a4…891c34f5`).

## 2026-12-02: 256-byte configuration descriptor limit logged (README only)

- Known limitations: a device with a configuration descriptor over 256
  bytes is never set up (slow blink, power stays on). Accepted as no risk
  to the drive or the evidence; no firmware change.

## 2026-12-01: status LED moved to the middle LED

- `src/board.cpp` (custom PCB): the status LED is now the middle LED, pad
  `GPIO_B1_09` (GPIO7 bit 25), instead of the top LED, pad `GPIO_B1_08`.
- New `firmware_ivt.bin` SHA-256
  `13bc33a4cbec73ef56205aab18109df2dbe85f5f36d8c3b0a8829d77891c34f5`
  (README updated). The boot header (first 4 KB) is unchanged, so it
  flashes the same way. Version still reported as 1.3.

## 2026-11-29: library folder fixed (no firmware change)

- `lib/lib/Adafruit_TinyUSB_Arduino` moved to `lib/Adafruit_TinyUSB_Arduino`.
  One level too deep, PlatformIO couldn't find it and the build failed
  (`Adafruit_TinyUSB.h: No such file`). Rebuilt: `firmware_ivt.bin` SHA-256
  `242274c7…eb65922`, matching the README.

## 2026-11-25: field release 1.3 (custom PCB)

- **Fixes (since 1.0):** a drive whose block size isn't 512 bytes, or that
  reports 0 blocks, is rejected (before, it stayed powered and the LED
  showed a present drive). A drive that stops answering is rejected after
  20 s: a read over 20 s, or checks unfinished 20 s after it was plugged in.
- **Reorganized code, same behaviour:** single-purpose modules
  (`host_side`, `drive_check`/`fs_parse`, `passthrough`,
  `device_side`, `connection`, `status_led`, `board`); named constants;
  one rejection function.
- **No diagnostic code:** no serial console, speed test, SCSI record or RAM
  test disk in this folder; the library's SCSI trace hook is removed.
- Version 1.3 (SCSI INQUIRY).
- Builds. **Not yet tested on hardware.**
