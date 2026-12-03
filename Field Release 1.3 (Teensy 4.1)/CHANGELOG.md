# Changelog

Full history: the `Diagnostic Build 1.3d` folder's CHANGELOG.md. Test log:
`TESTING.md` at the repository root.

## 2026-12-03: comments brought up to date (no firmware change)

- Comment-only edits in `src/drive_check.cpp`, `src/main.cpp`,
  `src/passthrough.cpp` and `tusb_config_teensy4.h`. Rebuilt:
  `firmware.hex` unchanged (`2677f1ee…532bf8e5`).

## 2026-12-02: 256-byte configuration descriptor limit logged (README only)

- Known limitations: a device with a configuration descriptor over 256
  bytes is never set up (slow blink, power stays on). Accepted as no risk
  to the drive or the evidence; no firmware change.

## 2026-12-01: custom PCB LED change in the shared source (no change here)

- `src/board.cpp`: the custom PCB branch now uses the middle LED (pad
  `GPIO_B1_09`). That code isn't built for the Teensy; `firmware.hex` is
  unchanged (`2677f1ee…532bf8e5`, checked after rebuilding).

## 2026-11-29: library folder fixed (no firmware change)

- `lib/lib/Adafruit_TinyUSB_Arduino` moved to `lib/Adafruit_TinyUSB_Arduino`.
  One level too deep, PlatformIO couldn't find it and the build failed
  (`Adafruit_TinyUSB.h: No such file`). Rebuilt: `firmware.hex` SHA-256
  `2677f1ee…532bf8e5`, matching the README.

## 2026-11-25: field release 1.3 (Teensy 4.1)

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
