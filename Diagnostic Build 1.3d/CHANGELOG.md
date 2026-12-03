# Changelog

## 2026-12-03: S3.3 setup time and enclosure (documentation only)

- `docs/SRS Test Case Status.docx`: S3.3 criterion 1 pass (files
  accessible in about 36.24 s, limit 60 s) and criterion 3 pass (the
  enclosure leaves both USB ports usable); test plan item 8 note. Counts
  now 75 pass, 3 partial, 8 not run, 6 blocked.
- `TESTING.md`: test log entry.

## 2026-12-03: S4.1 complete, USB-C on the PCB, stale text (documentation only)

`docs/SRS Test Case Status.docx`:
- S4.1 criteria 1, 2 and 4: pass. exFAT was tested on the iPhone 17e
  (2026-11-27, 2026-11-29); the team accepts Fredy Perez's documentation
  set for the Android test. All S4.1 criteria now pass.
- S1.4 test case 1 and criterion 1: pass, over the custom PCB's USB-C port
  (P2–P6).
- S4.2 criterion 4: rejection also recorded on the PCB (P9); still partial
  (no approved SRS state table).
- Test plan items 1 and 9: pass. Subtitle, summary, gaps, hardware note,
  "tests that can be run next" and the Android note brought up to date;
  `docs/TESTING.md` references now `TESTING.md`.
- Counts now 73 pass, 4 partial, 8 not run, 7 blocked.

`TESTING.md`: the Android entry notes that Fredy Perez's documentation is
accepted as complete.

## 2026-12-03: sourcing, layout review and acquisition record (documentation only)

`docs/SRS Test Case Status.docx`:
- S1.2 test case 4 and all of S2.1: pass. Sourcing is covered in the
  team's separate sourcing documentation (not in this repository); the
  sponsor cleared the team on Fla. Stat. § 287.138 compliance.
- S2.2 test cases 1–3: pass, the PCB layout was reviewed. Test case 5 and
  criterion 4 stay not run: fine details (measured impedance, USB timing
  and signal quality) can't be tested with the equipment and time
  available; no further action planned.
- S4.1 criterion 3: pass, confirmed with the sponsor (Axon's logging is
  the acquisition record).
- Test plan items 3 (pass) and 4 (partial). Counts now 68 pass, 9
  partial, 8 not run, 7 blocked.

## 2026-12-03: device weight recorded (documentation only)

- S3.1: the complete device (custom PCB in its enclosure with the adapter)
  weighs 18.8 g, under the 20 g limit. Weighed by Samuel Luongo; reviewed
  by Lucas. Recorded in `TESTING.md` (results summary, test log) and
  `docs/SRS Test Case Status.docx`: S3.1 test cases 1–3 and the
  criterion pass (USF mechanical lab scale, assumed calibrated); test plan
  item 6 pass; a tests-on-record row added. Counts now 56 pass, 9
  partial, 20 not run, 7 blocked.

## 2026-12-03: TESTING.md moved to the repository root (documentation only)

- `docs/TESTING.md` → `TESTING.md` at the repository root, next to the
  overall README, since it covers all three builds. Moved with `git mv`.
  References updated in all four READMEs and both field CHANGELOG headers.
  Older CHANGELOG entries keep the old path.

## 2026-12-03: READMEs and docs brought up to date (documentation only)

- Status sections in all four READMEs: software complete; PCB tests P1–P12
  pass, P13 on hold; the Teensy results. Removed "not yet tested on
  hardware".
- `README.md` (this folder), known gaps: an unreadable drive is rejected by
  the 20 s timeout, not at once.
- `docs/TESTING.md`: 2026-12-03 results summary; P1 re-checked against the
  current image (`13bc33a4…`); a README reference fixed.
- `docs/BRINGUP.md`: status note (bring-up complete, W25Q16DV, fuse burned).

## 2026-12-03: comments brought up to date (no firmware change)

Comment-only review of all three folders. Rebuilt: custom PCB
`firmware_ivt.bin` still `13bc33a4…891c34f5`, Teensy 4.1 `firmware.hex`
still `2677f1ee…532bf8e5`; `dev_teensy41` builds.

- `src/drive_check.cpp`: a drive that refuses a read by stalling is
  rejected by the 20 s timeout, not at once (2026-12-03 gadget finding);
  `drive_check_begin()` also checks the drive isn't empty.
- `src/main.cpp`, `src/passthrough.cpp`: README references no longer name
  a heading that only the Diagnostic Build's README has.
- `lib/.../tusb_config_teensy4.h`: the 256-byte configuration descriptor
  limit is now explained where it is set.
- `Field Release 1.3 (custom PCB)/platformio.ini`: status LED is
  `GPIO_B1_09`, not `GPIO_B1_08`.

## 2026-12-03: bad-drive gadget results on the custom PCB (documentation only)

- `docs/TESTING.md`: P9 and P11 results from the bad-drive gadget
  (`Downloads\bad-drive-gadget`, a storage-only RP2350-Zero fake drive with
  one build per drive check), custom PCB, iPhone 17e and iPad (A16), run by
  Samuel Luongo, reviewer to be recorded. Control accepted; ten scenarios
  rejected (seven at once, three by the 20 s drive timeout). P11's method
  is now the gadget's `r10_stall` build. New P9 rows for the 4096-byte,
  unreadable-sector, partition-past-the-end, no-partitions and
  unreadable-partition cases. Test log entry, including the finding that
  TinyUSB's host driver doesn't clear an endpoint stall, so unreadable
  drives are caught by the timeout rather than at once.
- `docs/SRS Test Case Status.docx`: new "Tests on record" row. No status
  changes.
- S1.1 rejection set on the custom PCB, run by Samuel Luongo: Pico HID+MSC
  gadget, USB keyboard and USB network adapter (2026-12-02), real GPT and
  NTFS drives (date not recorded), all rejected. P9 rows added (the gadget
  GPT/NTFS rows are now labelled "(gadget)"), a test log entry, and a
  "Tests on record" row. Reviewer to be recorded.
- Custom PCB P2, P3, P4, P7, P8 and P10 recorded as Pass (2026-12-02,
  Samuel Luongo); P6 Pass (1 GB to the iPhone in about 30.17 s = 33.1 MB/s,
  hash matches); P5 run to completion on the Teensy 4.1 development board, with
  a single hash accepted on the PCB (same software); P13 on hold.

## 2026-12-02: 256-byte configuration descriptor limit logged (documentation only)

- Known limitations in all four READMEs: a device with a configuration
  descriptor over 256 bytes (`CFG_TUH_ENUMERATION_BUFSIZE`) is never set
  up, not formally rejected. Plain drives are about 32–85 bytes; only
  composite devices exceed it. Accepted as no risk to the drive or the
  evidence; no firmware change.

## 2026-12-02: current draw was on the custom PCB (documentation only)

- The 2026-12-01 current measurement (peak 220 mA, idle 170 mA) was on the
  custom PCB, not the Teensy 4.1. Corrected in `docs/TESTING.md` (test log;
  P12 recorded as Pass) and `docs/SRS Test Case Status.docx`: S3.2 test
  cases 2 and 3 and criterion 1 Partial → Pass; criterion 2 (idle ≤ 50 mA)
  stays Blocked. Summary now 52 pass, 9 partial, 20 not run, 11 blocked.

## 2026-12-01: custom PCB status LED moved to the middle LED

- `src/board.cpp` (all three folders, identical): with `CUSTOM_PCB`, the
  status LED is the middle LED, pad `GPIO_B1_09` (GPIO7 bit 25), instead of
  the top LED, pad `GPIO_B1_08`. The Teensy branch (pin 13) is unchanged.
- Rebuilt: custom PCB `firmware_ivt.bin` is now `13bc33a4…891c34f5`
  (READMEs updated; boot header unchanged); Teensy 4.1 `firmware.hex` is
  unchanged (`2677f1ee…532bf8e5`); `dev_teensy41` builds. Test P1's
  2026-11-25 hash (`242274c7…`) is for the previous PCB image.

## 2026-12-01: sponsor decision on S4.1 criterion 5 (documentation only)

- The sponsor (Major Ross) says the hash tests and Axon's logging system
  fulfil S4.1 criterion 5, the acquisition record. No acquisition record
  will be built into the bridge.
- `docs/SRS Test Case Status.docx`: S4.1 criterion 5 Blocked → Pass, on
  the sponsor's decision. Criterion 3 stays Not run, with its evidence
  updated. Test Plan item 9 and the summary updated: 92 items, 49 pass,
  9 partial, 23 not run, 11 blocked.
- New test recorded: current draw on the Teensy 4.1 (S3.2), peak 220 mA
  during a transfer and idle 170 mA. `docs/TESTING.md` test log; SRS status
  doc: S3.2 test cases 2 and 3 and criterion 1 Not run → Partial
  (development board); criterion 2 (idle ≤ 50 mA) stays Blocked, with the
  170 mA noted; a new "Tests on record" row; Test Plan item 7. Summary now
  49 pass, 12 partial, 20 not run, 11 blocked.

## 2026-11-30: test reviewer recorded (documentation only)

- Fredy Perez reviewed five tests: 2026-11-04 read-ahead, 2026-11-12 SRS
  tests, 2026-11-15 HID gadget rejection, 2026-11-27/29 exFAT and USB-C
  drive, 2026-11-29 rejection set. Added to
  `docs/TESTING.md` (test log) and `docs/SRS Test Case Status.docx` ("Tests
  on record" and the record-keeping notes). Samuel Luongo is recorded as
  the executor of the 2026-11-04 and 2026-11-15 tests.
- Isaac Dube reviewed the Android test (Galaxy A16 5G, run by Fredy Perez).
- Samuel Luongo reviewed the 2026-11-25 PC checks run by Claude Code (unit
  tests and the PCB image hash, test P1).
- New test recorded: 2026-11-30, Pico HID+MSC gadget rejected (run by
  Samuel Luongo, reviewed by Fredy Perez), replacing the unrecorded
  2026-11-15 result. Added to `docs/TESTING.md` and the SRS status doc.

## 2026-11-29: library folder fixed (no firmware change)

- In all three folders, `lib/lib/Adafruit_TinyUSB_Arduino` moved to
  `lib/Adafruit_TinyUSB_Arduino`. One level too deep, PlatformIO couldn't
  find it and every build failed (`Adafruit_TinyUSB.h: No such file`).
- Rebuilt after the move: `dev_teensy41` builds and the 12 native unit tests
  pass. The field images match their READMEs: custom PCB `firmware_ivt.bin`
  `242274c7…eb65922`, Teensy 4.1 `firmware.hex` `2677f1ee…532bf8e5`.

## 2026-11-29: test results recorded (documentation only)

No firmware change.
- `docs/TESTING.md`: new 2026-11-29 status in the results summary, and
  three test log entries: the Galaxy A16 5G (Android) test, exFAT with a
  USB-C drive through an adapter, and the S1.1 rejection set (GPT, NTFS,
  corrupted boot sector, keyboard, network adapter).
- `docs/SRS Test Case Status.docx`: status as of 2026-11-29. Added S1.1
  test case 5 (SRS v2.2) and three rows in "Tests on record". S1.4 test case
  6 and S3.3 test case 7 are now Pass, and S4.2 criterion 4 is now Partial.
  Updated the evidence for exFAT and Android, the summary (92 items: 48
  pass, 9 partial, 23 not run, 12 blocked), the next tests and the
  record-keeping notes.
- Android test drive added (PNY FAT32 "ESD-USB") in both documents.

## 2026-11-25: three separate build folders

At the team's request the firmware is kept as three separate folders
instead of one repository:
- `Diagnostic Build 1.3d` (this folder): Teensy 4.1, src/ plus diag/;
  environments dev_teensy41, dev_rwtest, custom_board_blink, native.
- `Field Release 1.3 (Teensy 4.1)` and `Field Release 1.3 (custom PCB)`:
  src/ only, no diagnostic code.
All three hold the same src/ (checked identical). A firmware fix must be
made in all three. The 1.3 entry below describes how the code got here.

## 2026-11-25 (version 1.3): no diagnostic code in field releases

Field releases must not contain source code for diagnostic tooling. In
1.2 the field *images* had none, but the diagnostic source sat in `src/`
next to the firmware and was left out only at build time, and shared files
named it (`speed_test_running()`, `console_begin()`, `#if BRINGUP_RAMDISK`,
`FIELD_BUILD` stubs).

- **`diag/`**: all diagnostic tooling moved here from `src/`:
  `console.*`, `speed_test.*`, `scsi_trace.*`, `ramdisk.cpp`. New
  `diag/addons_diag.cpp` connects them to the hooks below. Only the dev
  environments compile `diag/` (`build_src_filter`).
- **`src/addons.h/.cpp`**: neutral hooks, `addon_begin()`, `addon_task()`,
  `addon_drive_busy()`, `addon_drive_removed()`, with weak do-nothing
  defaults. `main.cpp`, `passthrough.cpp`, `status_led.cpp` and
  `host_side.cpp` call these instead of the tools.
- **`src/` no longer names any diagnostic tool** or build: `FIELD_BUILD`
  and `BRINGUP_*` are gone from `src/`. `config.h` now holds neutral
  settings with field defaults (`BRIDGE_LOG` 0,
  `BRIDGE_ATTACH_WITHOUT_DRIVE_MS` 0, the version and names); the dev
  environments set them with `-D`.
- **Write refusal moved into `passthrough.cpp`** (`disk_write_cb()`,
  `disk_writable_cb()` in `disk.h`; `msc_read_cb` renamed
  `disk_read_cb`), so `device_side.cpp` no longer needs a RAM disk `#if`.
- **Library:** the SCSI trace hook in `msc_device.c/.h` is inside
  `#if CFG_TUD_MSC_TRACE` blocks; only dev builds set it. Field images no
  longer call the hook at all.
- **`scripts/export_field_release.py`**: writes a field release as its own
  source folder: `src/`, `lib/` (trace blocks removed), `include/`, a
  `platformio.ini` with only that environment, a README from `release/`,
  and for the PCB the SPT layout. It then scans every code file and fails
  if anything diagnostic is left. Exported:
  `Downloads/Field Release 1.3 (custom PCB)` and
  `Downloads/Field Release 1.3 (Teensy 4.1)`. Each builds on its own to the
  same image, byte for byte, as this repository.
- Checked in the linked images: dev builds contain the console, speed test,
  SCSI record and trace hook; field builds contain none of them.
- `dev_rwtest`: the RAM disk now follows the same connection rules as the
  passthrough (it is "presented" from power-up, so it connects at once).
  Unlike before, a flash drive rejected while it runs disconnects it.
- Version: field 1.3, dev 1.3d (field images changed, so 1.2 is not reused).
  1.2 was never flashed.
- README: field releases section, code map with `diag/`, the rule that
  diagnostic code goes in `diag/` only, release steps.
- The 1.1 release folders were renamed `... 1.1 (OUT OF DATE)`.
- All builds pass; unit tests pass. **Not yet tested on hardware.**

## 2026-11-25 (version 1.2): one project, restructured

### One project for every build

The dev project and the two field release folders (`Field Release`,
`Field Release Devboard`, both 1.1) are merged into this one project, under
git. One `platformio.ini` builds `dev_teensy41` (was `teensy41_tinyusb`),
`dev_rwtest` (was `teensy41_tinyusb_rwtest`), `field_teensy41`,
`field_pcb`, `custom_board_blink`, and the new `native` unit tests. The
Teensy core is pinned to `teensy@6.0.0` for every build. The old folders
are kept unchanged outside this repository.

- Baseline commit: the merged source with no code change. `field_teensy41`
  built byte-identical to release 1.1 (`9d170a53…`).
- `lib/`: the field releases' library (adds CDC-off and custom-PCB host
  power to the dev library; docs/TINYUSB-PORT.md).
- `ld/`, `scripts/spt_bin.py` (was `spt_bin.py`), `src/spt_vectors.c`: from
  the PCB release, used by `field_pcb` only.

### Restructured into modules (no intended behaviour change)

From the code review of 2026-11-25 (all items but the non-blocking
reconnect):
- `main.cpp` only calls the modules. Split out: `connection.cpp` (when the
  phone is connected; the rejection power cut), `status_led.cpp`,
  `console.cpp` (dev builds: status line, serial commands), `board.cpp`
  (LED and drive power per board).
- `disk.h`: what the phone sees, implemented by `passthrough.cpp` (was the
  passthrough half of `device_side.cpp`) or `ramdisk.cpp` (was
  `ramdisk.h` plus the RAM disk half of `device_side.cpp`), picked by
  `build_src_filter` instead of `#if BRINGUP_RAMDISK`.
- `fs_parse.cpp`: the MBR and boot sector parsing from `drive_check.cpp`,
  with no USB code, so it runs in PC unit tests
  (`test/test_fs_parse`, `pio test -e native`, 12 tests pass). One
  `fs_detect()` replaces three copies of the file system detection; one
  `mbr_entry()` replaces three copies of the partition entry reads. Byte
  offsets are named constants.
- `drive_reject(reason)` (`host_side.cpp`): the one way to reject a drive,
  always logged. Was a direct flag write in four places, some unlogged.
  The HID/descriptor rejection now logs a reason too.
- `LOG()` (`log.h`): one log macro for dev and field builds (field builds
  print nothing), so the same source builds both.
- Module state is private; shared through functions: `drive_addr()`,
  `drive_rejected()`, `drive_mount_ms()`, `disk_presented()`,
  `disk_last_read_ms()`, `speed_test_running()`. The `s_*` globals and
  `extern`s are gone.
- Renamed: `passthrough_timeout_task` → `drive_timeout_task`,
  `kPassthroughTimeoutMs` → `kDriveTimeoutMs`, `passthrough_present` /
  `_withdraw` → `disk_present` / `disk_withdraw`, `bench_*` →
  `speed_test_*`.
- Named constants for the LED timings, the status interval, the reconnect
  gap and `kBlockSize` (512).
- `config.h`: the version and names reported to the phone. Field 1.2, dev
  1.2d, RAM disk 0.1 (dev was 0.2, then 1.1 in the merged baseline).
- TinyUSB completion callbacks all return `true` (TinyUSB ignores the
  value; some returned `false`).
- `volatile` removed: all this code runs in `loop()`/`yield()`; the USB
  interrupts only queue events.
- The drive checks' sector buffer is 512 bytes (was 4096; only 512-byte
  blocks get that far). RAM use 3.5 KB lower.

All firmware builds pass; unit tests pass. **Not yet tested on hardware.**
Release hashes: README, "Release images (1.2)".

### Documentation

- README rewritten: builds, getting started, flashing (Teensy 4.1 and the
  PCB through SPT), behaviour, LED, code map, how to work on the code,
  known gaps (now including HAB).
- Moved out of the README: `docs/TESTING.md` (test procedure, results, test
  log), `docs/BRINGUP.md` (custom board bring-up), `docs/TINYUSB-PORT.md`
  (library additions and patches).
- The field releases' READMEs are replaced by the README; their changelog
  entries are below, under "Field releases".
- REFERENCES: file and symbol names updated for the new layout.
- Test results and SRS status (`.docx`) and the read-ahead design notes
  moved into `docs/`.

## Field releases (separate folders, 2026-11-19 to 2026-11-25)

Entries from the field release folders' own changelogs. Their other entries
are the same as the ones below.

### Custom PCB (`Field Release`, env `field_pcb`)

#### 2026-11-25 (field release 1.1)

Made from the 1.0 folder, which is kept as `Field Release (OUT OF DATE)`.
Same two fixes as the development project (its CHANGELOG, 2026-11-25).

- **Block size (was fail-open):** `drive_check_begin()` rejects a drive
  whose block size isn't 512 bytes, or that reports 0 blocks, before
  reading it. `passthrough_present()` now sets `s_drive_rejected` instead
  of only returning. Before, such a drive stayed powered and the LED showed
  a present drive.
- **Drive timeout:** new `passthrough_timeout_task()`
  (`src/device_side.cpp`), called from `loop()`. A read-ahead read over
  20 s, or checks unfinished 20 s after mount (`s_drive_mount_ms`,
  `src/host_side.cpp`), rejects the drive: power cut, phone disconnected,
  double blink. 20 s: REFERENCES §9.
- `src/main.cpp`: SCSI INQUIRY version `1.1` (was `1.0`).
- `firmware_ivt_v1.1.bin`: a copy of the build's `firmware_ivt.bin` in the
  folder root, so it's easy to find. The first-attempt bin from 1.0
  (`firmware_spt_first_flash.bin`) was not carried over.
- README: new hashes; status (1.1 not yet flashed); step-by-step SPT
  flashing for `firmware_ivt.bin` at `0x60001000`.
- REFERENCES: new §9 (sources for the 20 s timeout).
- README: what it does (timeout), known limitations (the two fixed items
  removed, iPhone timeout not measured added).
- Builds. Not yet tested on hardware.

#### 2026-11-19 (field release)

#### Boots on the custom PCB

- `firmware_ivt.bin`, written through SPT with the same steps as the team's
  MCUXpresso blink test, boots on the PCB (2026-11-19). First Teensy-core
  image to run on the board. README now names it as the file to flash.
- Drive passthrough, write refusal, rejection and removal not yet tested
  on the PCB.

#### `firmware_spt.hex` for SPT

- Likely cause of the failed first boot: a `.bin` holds no addresses, and
  SPT writes a bin from its base address (`0x60000000`). The application-
  only `firmware_spt.bin` then sat where SPT puts the FCB and IVT.
- `spt_bin.py` now also writes `firmware_spt.hex`: the application from
  `0x60002000` with its addresses, start address `0x600021F5`. README
  flashing steps use it. Not yet tested on the PCB.

#### Development code removed from the source; IVT image for SPT

- Deleted `src/speed_test.*`, `src/scsi_trace.*`, `src/ramdisk.h` and
  `src/config.h`. `main.cpp`, `host_side.cpp`, `device_side.*` and
  `drive_check.cpp` now contain only the field behavior: no log lines, no
  `FIELD_BUILD` / `BRINGUP_RAMDISK` switches, no Teensy 4.1 LED branch.
  `tuh_mount_cb` / `tuh_umount_cb` (logging only) removed. Behavior
  unchanged; no log text or serial code in the image.
- `platformio.ini`: `-DFIELD_BUILD` and `build_src_filter` removed.
- First boot attempt on the PCB fell back to the serial downloader (the
  ROM rejected the image). `spt_bin.py` now also writes `firmware_ivt.bin`
  (from `0x60001000`, CSF pointer cleared), the same layout as the team's
  working MCUXpresso blink image. Not yet tested.
- The bin from the first attempt is kept as `firmware_spt_first_flash.bin`.

#### SPT-compatible image layout

SPT's build flow expects the application, with an Arm vector table, at
`0x60002000` and writes its own FCB and IVT. The Teensy core starts code at
`0x60001400` and keeps its vector table in RAM, so SPT rejected the image.
SPT's RT1060 data confirms FlexSPI NOR uses FCB offset `0x0` and IVT offset
`0x1000` (the `0x400` IVT offset is for NAND/SD/eMMC).

- `ld/imxrt1062_spt.ld`: copy of the core's `imxrt1062.ld`; the boot headers
  are padded to `0x60002000` and `.spt_vectors` is placed first there.
- `src/spt_vectors.c`: `{_estack, ResetHandler}` at `0x60002000`
  (`CUSTOM_PCB` only).
- `spt_bin.py`: post-build step writing `firmware_spt.bin` (the image from
  `0x60002000`).
- `platformio.ini`: `board_build.ldscript` and `extra_scripts` for
  `field_pcb`.
- `README.md`: flashing now uses `firmware_spt.bin` through SPT's build
  flow; new hashes. Not yet tested on the PCB.

#### Version 1.0, release README

- `src/main.cpp`: SCSI INQUIRY version is now `1.0` (was `0.2`).
- `README.md` is now the release README: what the bridge does, the LED,
  how to open, build and work in the project, flashing, image SHA-256,
  known limitations, licenses. The development README is kept as
  `README-dev.md`, with a note that its diagnostics aren't in this build.
- Clean rebuilds give the same image hash.

#### Field build (field_pcb)

A release copy with the development features removed, per the DDD's field
build. Built, not yet hardware-tested.

- `platformio.ini`: one env, `field_pcb` (custom RT1062 PCB, built as a Teensy 4.0, `-DCUSTOM_PCB`). `-DFIELD_BUILD=1
  -DCFG_TUD_CDC=0`; `speed_test.cpp` and `scsi_trace.cpp` are not built.
  Platform pinned to `teensy@6.0.0` (Teensyduino 1.62). The RAM test disk
  and blink envs are not in this copy.
- No USB serial port: the phone/PC sees mass storage only. This also
  removes the 134-baud "reboot to bootloader" path.
- `src/config.h`: `FIELD_BUILD` switch; log calls go to a stub
  (`NullLog SerialTinyUSB`) and compile to nothing. A field build with the
  RAM test disk is a compile error.
- `src/main.cpp`: no 3 s "no medium" connect. The bridge is connected to the
  phone only while a drive that passed the checks is presented. No status
  line, serial commands, speed test or SCSI record (no EEPROM writes).
  Product string is "Evidence Bridge" (was "Evidence Bridge bring-up").
- `src/device_side.cpp`, `src/host_side.cpp`: speed-test references left
  out of the field build.
- Library (TEENSY4 PORT, so it builds with CDC off):
  `Adafruit_TinyUSB.h` includes `Adafruit_TinyUSB_API.h` directly;
  `Adafruit_TinyUSB_API.cpp` builds `TinyUSB_Device_FlushCDC()` only with
  CDC; `Adafruit_USBD_Device.cpp` skips `SerialTinyUSB.begin()` and the
  IAD device class without CDC; the teensy4 port's `yield()` calls
  `TinyUSB_Device_FlushCDC()` only with CDC.
- Flash with NXP's tools (switch 01), run with switch 00.

### Teensy 4.1 (`Field Release Devboard`, env `field_teensy41`)

#### 2026-11-25 (field release 1.1)

Made from the 1.0 folder, which is kept as `Field Release Devboard (OUT OF DATE)`.
Same two fixes as the development project (its CHANGELOG, 2026-11-25).

- **Block size (was fail-open):** `drive_check_begin()` rejects a drive
  whose block size isn't 512 bytes, or that reports 0 blocks, before
  reading it. `passthrough_present()` now sets `s_drive_rejected` instead
  of only returning. Before, such a drive stayed powered and the LED showed
  a present drive.
- **Drive timeout:** new `passthrough_timeout_task()`
  (`src/device_side.cpp`), called from `loop()`. A read-ahead read over
  20 s, or checks unfinished 20 s after mount (`s_drive_mount_ms`,
  `src/host_side.cpp`), rejects the drive: power cut, phone disconnected,
  double blink. 20 s: REFERENCES §9.
- `src/main.cpp`: SCSI INQUIRY version `1.1` (was `1.0`).
- README: new hash; Teensy Loader steps without PlatformIO.
- REFERENCES: new §9 (sources for the 20 s timeout).
- README: what it does (timeout), known limitations (the two fixed items
  removed, iPhone timeout not measured added).
- Builds. Not yet tested on hardware.

#### 2026-11-19 (field release)

#### Version 1.0, release README

- `src/main.cpp`: SCSI INQUIRY version is now `1.0` (was `0.2`).
- `README.md` is now the release README: what the bridge does, the LED,
  how to open, build and work in the project, flashing, image SHA-256,
  known limitations, licenses. The development README is kept as
  `README-dev.md`, with a note that its diagnostics aren't in this build.
- Clean rebuilds give the same image hash.

#### Field build (field_teensy41)

A release copy with the development features removed, per the DDD's field
build. Built, not yet hardware-tested.

- `platformio.ini`: one env, `field_teensy41` (Teensy 4.1). `-DFIELD_BUILD=1
  -DCFG_TUD_CDC=0`; `speed_test.cpp` and `scsi_trace.cpp` are not built.
  Platform pinned to `teensy@6.0.0` (Teensyduino 1.62). The RAM test disk
  and blink envs are not in this copy.
- No USB serial port: the phone/PC sees mass storage only. This also
  removes the 134-baud "reboot to bootloader" path.
- `src/config.h`: `FIELD_BUILD` switch; log calls go to a stub
  (`NullLog SerialTinyUSB`) and compile to nothing. A field build with the
  RAM test disk is a compile error.
- `src/main.cpp`: no 3 s "no medium" connect. The bridge is connected to the
  phone only while a drive that passed the checks is presented. No status
  line, serial commands, speed test or SCSI record (no EEPROM writes).
  Product string is "Evidence Bridge" (was "Evidence Bridge bring-up").
- `src/device_side.cpp`, `src/host_side.cpp`: speed-test references left
  out of the field build.
- Library (TEENSY4 PORT, so it builds with CDC off):
  `Adafruit_TinyUSB.h` includes `Adafruit_TinyUSB_API.h` directly;
  `Adafruit_TinyUSB_API.cpp` builds `TinyUSB_Device_FlushCDC()` only with
  CDC; `Adafruit_USBD_Device.cpp` skips `SerialTinyUSB.begin()` and the
  IAD device class without CDC; the teensy4 port's `yield()` calls
  `TinyUSB_Device_FlushCDC()` only with CDC.
- Upload with Teensy Loader; press the Program button (no serial port
  to reboot the board from).

## Development history

## 2026-11-25

### Fail-open on block size closed; drive timeout restored

Two open items from the DDD threat table.

**Block size (fail-open).** A drive whose block size was 0 or above 4096
skipped the checks without being rejected, and a drive that passed the
checks with a block size other than 512 was refused without being
rejected. Either way the drive stayed powered and the LED showed a present
drive.
- `src/drive_check.cpp`, `drive_check_begin()`: a block size other than 512,
  or 0 blocks, now calls `reject()` before anything is read.
- `src/device_side.cpp`, `passthrough_present()`: the non-512 branch now
  sets `s_drive_rejected` (can't be reached after the change above; kept so
  a later change can't reopen the gap).

**Stuck drive (no timeout since read-ahead, 2026-11-04).**
- `src/device_side.cpp`: new `passthrough_timeout_task()`, called from
  `loop()`. The drive is rejected (power cut, phone disconnected, double
  blink) if a read-ahead read takes longer than `kPassthroughTimeoutMs`, or
  if the checks haven't presented the drive that long after it mounted.
  Cutting power ends the stuck read, so a late reply can't land in
  `s_ahead`; the phone's waiting read fails in `passthrough_withdraw()`.
- `kPassthroughTimeoutMs` (declared, unused since 2026-11-04) raised from
  5 s to 20 s: below the phone's 30 s command timeout, above a hard drive's
  spin-up (REFERENCES §9).
- `src/host_side.cpp/.h`: `s_drive_mount_ms`, set in `tuh_msc_mount_cb()`.
- Not covered: the RAM test disk builds, and a drive that hangs before
  TinyUSB mounts it (LED shows no drive, nothing presented).

- README: block-size line, two new rejection reasons, known gap "no
  timeout" replaced by "iPhone command timeout not measured".
- REFERENCES: new §9, sources for the 20 s value.
- Renamed `Downloads/Field Release` and `Downloads/Field Release Devboard`
  to `… (OUT OF DATE)`: they don't have these fixes.
- New field releases 1.1 with both fixes, made from those copies:
  `Downloads/Field Release` (custom PCB, `firmware_ivt.bin`) and
  `Downloads/Field Release Devboard` (Teensy 4.1, `firmware.hex`). See
  their own CHANGELOGs.
- Both envs build. Not yet tested on hardware.

## 2026-11-15

### Rejecting a HID device sent the Teensy into its bootloader

Found with the Pico HID+MSC test gadget: instead of the rejection, the
Teensy's red bootloader LED came on. The interface check returns `false`
from `tuh_enum_descriptor_configuration_cb()`; TinyUSB then looks for the
next configuration, `TU_ASSERT(config_idx < bNumConfigurations)` fails
(`host/usbh.c`), and a failed check runs `BKPT` when a debugger is attached.
The Teensy's bootloader chip counts as one, so the CPU halted and the
bootloader took over. A hostile device could use this to put the bridge into
a reprogrammable state.

- `platformio.ini`: `-DCFG_TUSB_DEBUG_BREAKPOINT=tusb_no_halt`.
- `src/host_side.cpp`: `tusb_no_halt()`, empty. Failed TinyUSB checks now
  just return an error; the rejection proceeds (power cut, double blink).

### Connection: serial log with no drive, disconnect on removal

"Connected only while a drive is presented" (2026-11-12) removed the serial
log whenever no drive was presented. A 1 s disconnect/reconnect on every
drive change was tried first and failed on the iPhone: after the drive was
unplugged, the phone sent no more commands (SCSI record: no INQUIRY, so it
never noticed the disconnect) and Files kept the drive.

- `src/main.cpp`, `device_connection_task()`:
  - connects once a drive is presented;
  - with no drive since power-up, also connects after 3 s
    (`kAttachDeadlineMs`), for the serial log;
  - when the drive is removed, disconnects and stays disconnected until the
    next drive passes the checks (as on 2026-11-12, which worked on the
    iPhone 17e);
  - a drive presented while showing "no medium" gets a 1 s
    disconnect/reconnect. `delay()` keeps both USB stacks running (it calls
    `yield()`); only `loop()` pauses.
- The rejection path is unchanged: power cut, disconnected.
- Comments: file header, `setup()`, above `device_connection_task()`.
- README: connection behaviour and test steps 1–4.
- Not yet tested on hardware.

### Rejection LED state

A rejected drive showed the same slow blink as "no drive", so a deputy
couldn't tell them apart (SRS S4.2).

- `src/main.cpp`, `loop()`: when `s_drive_rejected` is set, the LED
  double-blinks: on 0–100 ms and 200–300 ms of every second. It takes
  priority over the other states and lasts until the bridge is unplugged.
  The drive's power is still cut on a rejection, as before.
- `src/main.cpp`: LED list in the file header comment updated.
- README: LED table, the rejection paragraph and Known gaps updated.
- Tried and reverted the same day: clearing the rejection when an
  acceptable drive is plugged in. That needed the rejected drive to keep
  its power, so the bridge could see it being swapped.
- Both envs build.

## 2026-11-12

### Custom board LED blink test

The custom RT1062 board now enumerates on the PC in serial-downloader mode
(after a short was fixed). Before porting the bridge firmware, a minimal
test checks that it runs our build at all. This doesn't change the bridge
firmware.

**New `bringup/blink/blink.cpp`:** blinks the two LEDs alternately, every
0.5 s. Alternating means one LED is always lit, so the test works whichever
way the LEDs are wired.

```cpp
void setup() {
  IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_08 = 5; // ALT5 = GPIO
  IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_09 = 5;
  GPIO7_GDIR |= (1u << 24) | (1u << 25); // both outputs
  GPIO7_DR_SET = (1u << 25);             // middle high, top low
}

void loop() {
  GPIO7_DR_TOGGLE = (1u << 24) | (1u << 25); // swap them
  delay(500);
}
```

- The LED pads aren't Teensy pins, so `pinMode()`/`digitalWrite()` can't
  reach them; the registers are written directly.
- GPIO2 (where the LEDs are) is driven through **GPIO7**, because the Teensy
  core's `startup.c` moves GPIO1–4 onto the fast GPIO6–9.

**New env in `platformio.ini`:**

```ini
[env:custom_board_blink]
platform = teensy
board = teensy40
framework = arduino
build_src_filter = -<*> +<../bringup/blink/>
```

- `board = teensy40`: the custom board has 2 MB of flash like the Teensy
  4.0 (the 4.1 has 8 MB), so the boot header's flash size and the memory
  layout match.
- `build_src_filter`: builds only `bringup/blink/`, so none of `src/` (the
  bridge firmware) is compiled into it, and the bridge envs don't pick up
  the blink test.

**Checked:** builds with no warnings (18 KB). The `.hex` starts at
`0x60000000` with the flash config block (`FCFB`), and the IVT (tag `D1`) is
at `0x60001000`, which is where the RT1062 boot ROM looks for them. Not yet
run on the custom board.

**Docs:**
- README: a new "Custom board bring-up" section: build, convert to `.bin`,
  write with SPT or `blhost` (raw at `0x60000000`, quad SPI option
  `0xC0000007` to set the flash's QE bit), and a table of what each result
  means.
- REFERENCES §3: the `startup.c` GPIO remap and the `imxrt.h` register
  names used.
- README boot step: per the DDD, both switch positions start the serial
  downloader until the `BT_FUSE_SEL` fuse is burned, so flash boot needs that
  fuse first (permanent; never the security fuses). Added an optional
  RAM-only check with NXP's LED example, which tests the chip and LEDs
  before any fuse is burned.
- README: the exact `BT_FUSE_SEL` burn steps (read first, then
  `efuse-program-once 0x06 00000010`, then verify), with the warning that
  the same fuse word holds `SEC_CONFIG`. REFERENCES §8: NXP AN12238 and the
  Embedded Artists guide as sources.
- Checked against SPT 26.09's own RT1060 data: the fuse locations are
  confirmed. **Correction:** the flash option word is now `0xC0000002`
  (50 MHz), not `0xC0000007`. On the RT1060 the last digit 7 means 120 MHz,
  which is above the BY25Q16's 100 MHz limit. README: SPT's Flash
  Programmer can load `firmware.hex` directly, so the `.bin` is only needed
  for `blhost`.

### Unplugging the drive now removes it from the phone

**Problem:** after the drive was unplugged from the bridge, the phone's
Files app kept showing ESD-USB and its files. The SCSI record (`l`) from
that phone session showed why:

```
 50  28 READ(10)                 x552   len 512    lba 0      ok
 51  28 READ(10)                 x1     len 512    lba 26624  FAILED(st 1) sense 2/3A NOT READY
 52  03 REQUEST SENSE            x1     len 18     ok
 ...  (the same failed read 13 times, then no more commands)
```

- The bridge withdrew the drive correctly. Every read after the unplug
  failed with "medium not present", so no old data was served, and Files
  was only showing a cached listing.
- The phone never reconnected. A reconnecting host always sends INQUIRY
  first, and none appears after the unplug. The bridge's 50 ms
  disconnect/reconnect was too short for this phone to notice. It also
  missed the reconnect when the drive was first plugged in, and only found
  the drive because it kept polling TEST UNIT READY (entries 0–46). Not
  every phone polls: the earlier iPhone record showed none.

**Fix:** the bridge is connected to the phone/PC only while a drive is
presented. Unplugging the drive disconnects the whole bridge, the same as
pulling a USB stick, so the phone has to drop it.

```cpp
// src/main.cpp, device_connection_task()

// before: connect once a drive is ready or after 3 s, then reconnect
// for 50 ms whenever the drive changed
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

// after: follow the drive
  if (s_pt_ready != attached) {
    attached = s_pt_ready;
    if (attached) {
      TinyUSBDevice.attach();
    } else {
      TinyUSBDevice.detach();
    }
  }
```

- `s_reenumerate` is removed (`src/device_side.cpp`, `src/device_side.h`).
  `passthrough_present()` and `passthrough_withdraw()` no longer set it,
  because `s_pt_ready` already says whether a drive is presented.
- `kAttachDeadlineMs` (the 3 s start-up wait) and the blocking `delay(50)`
  are gone.
- The rejection path is unchanged: power cut, disconnected.
- Comments updated: `src/main.cpp` file header, `setup()`, and above
  `device_connection_task()`.

**Side effects:**

- With no drive plugged in, the bridge doesn't appear on the PC at all, so
  neither does its serial log. Reading the SCSI record (`l`) and the
  134-baud no-button upload need a drive plugged in; otherwise use the
  Program button.
- The LED is unchanged: it follows the drive, not the phone connection.
- The "check read can't be started" side effect of the drive check change
  below can no longer happen. The `b` command needs the serial port, which
  exists only after a drive has passed the checks. Removed from README
  Known gaps.
- Both envs build with no warnings. Not yet tested on hardware.

**Docs:** README updated: the connection behaviour, upload step 1, and test
steps 2–5 (a new step 4 checks that unplugging the drive removes the
bridge). README Test log: the phone trace above, which also shows the PNY
drive passing the fail-closed checks.

**SRS Test Case Status.docx:** status date 2026-11-12. Two rows added to
"Tests on record" (the phone unplug trace, and this fix as built but
untested). "Tests that can be run next" now lists the fail-closed rejection
cases and a new drive-removal test. Record-keeping notes: the 2026-11-12
phone wasn't recorded, and it may not be the earlier iPhone (it polled for
a medium change, which the iPhone didn't).

### Drive checks now fail closed

Before this change, a drive could reach the phone without passing the
checks in four ways:

| Gap | Before | Now |
|---|---|---|
| Phone connects before the checks finish | Drive presented as soon as it was identified; checks ran afterwards | Presented only after every check passes |
| A check read fails | Logged; drive stayed presented | Rejected |
| GPT disk | Logged; drive presented unchecked | Rejected |
| NTFS, APFS, HFS+, unrecognized, blank | Logged; drive presented unchecked | Rejected |

"Rejected" works as before: the bridge cuts the drive's power and
disconnects from the phone/PC until the bridge is unplugged. Every rejection
now logs its reason, for example:

```
  layout: MBR, partition 1 type 0xEE at LBA 1
  REJECTED: GPT disk (only MBR or no partition table is accepted)
```

#### 1. The checks moved to their own file

The partition and boot sector checks moved from `src/host_side.cpp` into
the new `src/drive_check.cpp` / `src/drive_check.h`. `host_side.cpp` keeps
the USB host callbacks (including the descriptor check) and now just starts
the checks:

```cpp
// src/host_side.cpp, inquiry_cb()

// before
#if !BRINGUP_RAMDISK
  passthrough_present(dev_addr, block_count, block_size);   // phone sees it now
#endif
  ...
  // Log the partition layout / filesystem type (informational only)
  tuh_msc_read10(dev_addr, 0, s_sector, 0, 1, sector0_read_cb, 0);

// after
  // Presented to the phone/PC only if every check passes
  drive_check_begin(dev_addr);
```

`s_sector`, `s_mbr`, `check_vbr()`, `print_fs_type()`,
`read_next_partition()`, `partition_read_cb()` and `sector0_read_cb()` moved
with them. `print_fs_type()` is unchanged; the others changed as below.

#### 2. The drive is presented only at the end of the check chain

Two small helpers in `drive_check.cpp` end every path through the checks:

```cpp
static void reject(const char *why) {
  SerialTinyUSB.printf("  REJECTED: %s\r\n", why);
  s_drive_rejected = true;
}

// Every check passed: show the drive to the phone/PC
static void accept(uint8_t dev_addr) {
#if !BRINGUP_RAMDISK
  passthrough_present(dev_addr, tuh_msc_get_block_count(dev_addr, 0),
                      tuh_msc_get_block_size(dev_addr, 0));
#else
  (void)dev_addr;
#endif
}
```

`accept()` is called in only two places: after a no-partition-table volume
passes, and in `read_next_partition()` once no partitions are left to check:

```cpp
static void read_next_partition(uint8_t dev_addr, uint8_t i) {
  for (; i < 4; i++) {
    ...                       // start reading the next partition, return
  }
  accept(dev_addr);           // new: every partition passed
}
```

Until then `s_pt_ready` is false, so the phone sees "no medium" and any
read it sends is refused (`msc_read_cb()` returns -1).

#### 3. Failed check reads reject the drive

```cpp
// sector0_read_cb() -- partition_read_cb() is the same
// before
  if (cb_data->csw->status != 0) {
    SerialTinyUSB.println("  sector 0 read FAILED");
    return false;
  }
// after
  if (cb_data->csw->status != 0) {
    reject("sector 0 read failed");
    return false;
  }
```

Before, a malicious drive could fail the bridge's read of sector 0 and then
answer the phone's read of the same sector normally.

#### 4. Only FAT/exFAT, in an MBR or no-partition layout, is accepted

`check_vbr()` now returns its result, and it starts from "not OK", so any
boot sector that isn't FAT/exFAT fails:

```cpp
// before
static void check_vbr(const uint8_t *vbr, uint32_t blocks) {
  bool ok = true;             // unrecognized formats passed
  ...
  if (!ok) {
    s_drive_rejected = true;
  }
}
// after
static bool check_vbr(const uint8_t *vbr, uint32_t blocks) {
  bool ok = false;            // only FAT/exFAT can pass
  ...
  return ok;
}
```

`sector0_read_cb()` also rejects:

```cpp
  if (s_sector[510] != 0x55 || s_sector[511] != 0xAA) {
    reject("sector 0 has no boot signature (blank/unformatted?)");
    ...
    if (type == 0xEE) {         // was: log "GPT parsing not in this test", present
      reject("GPT disk (only MBR or no partition table is accepted)");
    ...
    if (start == 0 ||           // new: a partition can't start on the MBR itself
        (uint64_t)start + blocks > tuh_msc_get_block_count(dev_addr, 0)) {
      reject("partition overlaps sector 0 or runs past the end of the drive");
    ...
  if (!used) {                  // new: an MBR with no partitions
    reject("no partitions");
```

A failed check now stops the chain at once. Before, a partition running past
the end of the drive set the flag but the remaining partitions were still
read.

#### Side effects

- **Some legitimate drives are now rejected:** GPT disks (common on large
  and Mac-formatted drives), NTFS/APFS/HFS+, extended partitions, and FAT
  volumes without their usual type label. Reformat as FAT32 or exFAT with
  an MBR. Listed under README "Known gaps".
- **Drives with blocks larger than 512 bytes** (up to 4096) are now
  rejected, because their FAT/exFAT sector size isn't 512. Before, they were
  logged and not presented, but kept power.
- **A check read that can't be started** (for example the `b` speed test
  running at the same moment) leaves the drive unpresented and not rejected.
  Replug the drive.
- Build: both envs build with no warnings. Not yet tested on hardware.

#### Docs

- README: new status line; the drive check list rewritten; "drive is
  presented before the checks finish" removed from Known gaps; the format
  rules and the speed-test case added; test drive requirement now says MBR
  or no partition table.
- REFERENCES: §8 points at `src/drive_check.cpp` and adds the GPT protective
  MBR source; the 0xEE fact moved out of "Not from an outside source".

## 2026-11-09

- Suspicious drives are rejected: the bridge cuts the drive's power and
  disconnects from the phone/PC, and stays that way until the bridge is
  unplugged.
  - `src/host_side.cpp`: new `tuh_enum_descriptor_configuration_cb()`.
    Every USB interface must be mass storage. Anything else (for example a
    keyboard/HID), or a malformed descriptor list, rejects the device before
    TinyUSB sets it up, so its storage never mounts.
  - `src/host_side.cpp`: the partition and filesystem logging now also
    checks what it reads. All 4 MBR partitions are read (was: only
    partition 1), and each must fit on the drive. `check_vbr()` checks each
    partition's boot sector, or sector 0 when there is no partition table:
    FAT/exFAT sectors must be 512 bytes and the volume must fit inside its
    partition or drive.
  - `src/main.cpp`: `device_connection_task()` cuts the drive's 5V
    (`TinyUSB_Port_SetHostVbus(false)`) and detaches from the phone/PC once
    `s_drive_rejected` is set.
  - `src/host_side.h`: declares `s_drive_rejected`.
  - The log now lists every MBR partition and each one's filesystem.
  - Both envs build. Not yet tested on hardware.
- README: described the drive checks and their gaps. REFERENCES: added the
  TinyUSB facts the checks rely on (§2) and the format sources (new §8).

## 2026-11-04

- Tested read-ahead on hardware (Windows, 355.1 MB video, 3 runs each):
  median 20.14 s = 17.6 MB/s before, 11.64 s = 30.5 MB/s after (1.73×).
  All SHA-256 values match a direct read of the drive. Results added to the
  README. Not yet tested on iPhone.
- `src/device_side.cpp`: read-ahead. Phone reads no longer wait inside the
  callback. The drive is read in 16 KB pieces into a separate buffer, and
  the next piece is read while the current one goes to the phone. Requests
  past the end of the drive are now refused. The drive or a waiting phone
  read is cleaned up when the drive is presented or withdrawn. RAM use
  rises by 16 KB (the read-ahead buffer).
  - Side effect: the old 5 s read timeout is gone, so a drive that stops
    answering now hangs the phone's read until it is unplugged. Noted in the
    README known gaps.
- README: described read-ahead, updated the `b` command note and known gaps
  (no timeout, unchecked drive responses, read error codes), and noted that
  the synthesized volume is on hold until the sponsor meeting.
- REFERENCES: added the TinyUSB facts read-ahead relies on (§2) and the Axon
  upload sources for the parity test (new §7).
- Extracted `lib.zip` into `lib/`. Both envs build. Not yet tested on
  hardware.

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
