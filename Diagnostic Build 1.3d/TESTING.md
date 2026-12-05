# Testing

How to test the bridge, the results, and the dated test log, for all three
builds. Moved from the Diagnostic Build's README on 2026-11-25, and from
`Diagnostic Build 1.3d/docs/` to the repository root on 2026-12-03. Unit
tests for the drive checks' parsing run on a PC: `pio test -e native` in
`Diagnostic Build 1.3d` (its README, "Builds"). Where an entry below says
"README" without a folder, it means the README of the build being tested.

Environment names changed on 2026-11-25: `teensy41_tinyusb` is now
`dev_teensy41`, `teensy41_tinyusb_rwtest` is now `dev_rwtest`. Entries below
dated before then use the old names.

## Results summary

**Status (2026-12-03): software complete.** Field release 1.3 tested on
the custom PCB (results table under "Test procedure (custom PCB, field
release 1.3)", and the test log's last entries).
- P1–P12 pass: boot, drive accepted, writes refused, dataset hashes
  (Teensy run, single hash on the PCB), 1 GB to the iPhone at 33.1 MB/s
  with matching hash, LED states, removal, power cut, the 20 s timeout and
  current draw (220 mA peak).
- The full S1.1 rejection set is rejected on the PCB, plus every
  drive-check case, using the bad-drive gadget.
- Weight (S3.1): 18.8 g fully assembled, under the 20 g limit.
- P13 (handling) is blocked: the USB-C plug showed signs of fragility
  during testing, so the handling test was not run, to keep a working PCB
  for the other tests. Kevin Mikuta reviewed P3 (SRS S1.4 test
  case 1); reviewers for the other PCB tests are still to be recorded. Who ran and reviewed every
  test: "Executors and reviewers" below.

**Status (2026-11-29):** field release 1.3 tested on the Teensy 4.1 (test
log, last three entries).
- exFAT and a USB-C drive through an adapter work on the iPhone 17e. All
  10 dataset hashes match, and 1.01 GB copied at 32.6 MB/s.
- A second phone works: the Samsung Galaxy A16 5G (Android).
- Every device in the S1.1 rejection set is rejected: a keyboard, a USB
  network adapter, a GPT drive, an NTFS drive and a corrupted boot sector.
- Still not run on the custom PCB.

**Status (2026-11-25):** version 1.3 builds for all three folders and the
12 PC unit tests pass. 1.3 has **not been run on any hardware yet**. The
custom PCB booted field release 1.0 on 2026-11-19; nothing beyond booting
is recorded on the PCB. The PCB tests to run next, with a results table:
"Test procedure (custom PCB, field release 1.3)" below. SRS status:
`Diagnostic Build 1.3d/docs/SRS Test Case Status.docx`.

**Status (2026-09-30): read-only passthrough bridge working on hardware.**
With a flash drive in the Teensy 4.1's host port, the drive's files appear on
the connected phone or PC, read-only:

| Verified | Result |
|---|---|
| Windows | Drive visible with its real files. Writes refused ("The media is write protected"). High-Speed link. |
| iPhone (USB-C, Files app) | Drive opens and its files are readable. |
| End-to-end read speed (Windows) | 153.8 MB video in 9.26 s = **16.6 MB/s** (16 KB MSC buffer; was 13.1 s = 11.7 MB/s at 4 KB) |
| End-to-end read speed with read-ahead (Windows) | 355.1 MB video in 11.64 s = **30.5 MB/s** (median of 3; same file was 20.14 s = 17.6 MB/s before read-ahead). SHA-256 matches a direct read every time. |
| Drive-side read speed (Teensy only) | up to **32.8 MB/s** at 16 KB per read |

Test drive: PNY 64 GB USB 3.1, MBR, FAT32 volume "ESD-USB".

**2026-11-04: read-ahead added** (README) and tested on Windows: 1.73×
faster, file contents unchanged. iPhone 17e (2026-11-12): 1 GB copied in
31.93 s (31.3 MB/s), hash matches.

**2026-11-09: suspicious drives are rejected** (README). Not yet tested
on hardware.

**2026-11-12: the drive checks fail closed.** The phone sees a drive only
after every check passes; a failed check read or an unsupported format
rejects it. The PNY FAT32 drive passes (Windows and iPhone, 2026-11-12);
rejecting a bad drive is not yet tested on hardware.

## Test procedure (Teensy 4.1, dev build)

**You need:**
- the Teensy 4.1
- a USB host cable for the 5-pin header
- a FAT32 or exFAT flash drive, with an MBR or no partition table (GPT
  drives are rejected)
- a PC, and/or a USB-C phone with a USB-C to micro-USB cable

1. **Upload.** In VS Code, select **`env:dev_teensy41`** first. Then press the Teensy's **Program
   button** when PlatformIO asks: auto-reboot won't find the board, because
   it enumerates with Adafruit's VID/PID, not PJRC's.
   *No-button alternative:* open the Teensy's serial port at **134 baud** and
   close it. The board reboots into the bootloader and Teensy Loader programs
   it (verified working). Not available after a rejection or after a drive
   was removed (the bridge is disconnected); use the Program button or
   replug the bridge.
2. **PC, no drive.** After 3 s the serial port appears, and a drive with
   "no medium". The LED blinks slowly.
3. **Plug the flash drive into the Teensy.** The bridge disconnects for 1 s
   and reconnects, and "USF-G4 Evidence Bridge" appears with the drive's
   volume and files,
   **read-only**. Creating a file is refused. The log shows
   `[status] device mounted (high speed), drive present, serving it
   READ-ONLY`. **"high speed" confirms the 480 Mbps link (S1.2).**
4. **Unplug the flash drive.** The bridge disappears from the PC, volume and
   serial port together, until another drive is plugged in.
5. **Phone.** Plug the Teensy (with the drive in it) into the phone. After
   ~3–5 s the drive appears in Files → Browse under its own volume name.
   Unplugging the drive should remove it from Files.

**If something fails, send back:**
- which step failed
- the serial log
- the SCSI record: type `l` on the PC after a failed phone session
- what Windows Device Manager shows


## Test procedure (custom PCB, field release 1.3)

For the `Field Release 1.3 (custom PCB)` image. Flashing: that folder's
README. The field build has no serial log, so the LED and the phone/PC are
the only results. To see *why* a drive is rejected, run the same drive on
the Teensy with this folder's `dev_teensy41` build: it logs
`REJECTED: <reason>`.

**You need:**
- the PCB, the boot switch, and a USB-C cable to the PC (for flashing)
- the iPhone 17e and a USB-C to USB-C cable; a Windows PC
- the PNY FAT32 "ESD-USB" drive with `TestDataset\` and its manifest
  (2026-11-12 entry)
- drives to be rejected: a GPT drive, an NTFS drive, a blank drive
  (sector 0 zeroed), a drive with a damaged FAT boot sector, the Pico
  HID+MSC gadget, and a drive with 4096-byte blocks if one can be found
  (some USB hard-drive enclosures)
- a multimeter (5 V on the USB-A port) and a USB-C power meter (current)
- a timer

**Every result needs:** the date, the test ID, the firmware (1.3, image
SHA-256 from the README), the devices (phone model and OS version, drive),
who ran it, and who reviewed it (the SRS asks for both). Write the result in
the table below and a dated entry in the test log.

| ID | Test | Steps | Pass if | SRS |
|---|---|---|---|---|
| P1 | Image | `certutil -hashfile .pio\build\field_pcb\firmware_ivt.bin SHA256` | Matches the README | — |
| P2 | Flash and boot | Flash (README steps 1–4), switch to 00, power from the PC with no drive | Slow blink. Nothing new appears on the PC (no drive, no USB device). | S4.2 TC1 |
| P3 | Accept a drive | Plug the PNY drive into USB-A | LED solid. "ESD-USB" appears on the PC. Time it from plugging in. | S1.1, S4.2 TC2 |
| P4 | Write refusal | On Windows, the 9 write attempts from 2026-11-12; compare files, times and the raw first 8 MB before and after (on a direct connection) | All 9 refused; nothing changed | S4.1 |
| P5 | Phone, dataset | Bridge on the iPhone over USB-C. Hash all 10 files (Shortcuts, SHA-256). Time from plugging in until Files shows the drive. | 10 of 10 hashes match. Shown read-only. | S1.4 TC1–5, AC1 |
| P6 | Phone, 1 GB | Replug the bridge (empty the phone's cache), copy `1GB.bin` to On My iPhone, time it, hash the copy | ≤ 50 s (≥ 20 MB/s); hash matches | S2.2 AC2–3 |
| P7 | LED during a transfer | Watch the LED during P6 | Fast blink during, solid after | S4.2 TC3–4 |
| P8 | Removal | Unplug the drive during idle; time it until it disappears. Plug it back in. | Drive disappears from Files/PC; slow blink. Comes back on reinsertion with no replug of the bridge. | S1.1 |
| P9 | Rejections | For each drive to be rejected: power-cycle the bridge, plug it in, wait 25 s | Double blink; nothing appears on the phone; **0 V** on the USB-A port; stays until the bridge is unplugged | S4.2 AC4 |
| P10 | Host 5 V switch | Measure USB-A 5 V with the PNY drive in (P3) and after a P9 rejection | About 5 V accepted, about 0 V rejected | — |
| P11 | Drive timeout (20 s) | Bad-drive gadget (`Downloads\bad-drive-gadget`), build `r10_stall`: a storage-only RP2350-Zero that never answers a read. Plug it in, time it. | Double blink about 20 s after it stops answering | S1.1 C4 |
| P12 | Current | USB-C power meter between phone and bridge: idle with the drive in, and peak during P6 | Peak < 250 mA | S3.2 |
| P13 | Handling | SRS S3.3: during a long copy, lift 20 cm, rotate 90° each way, set down; 10 times; then compare hashes | No disconnect; hashes match | S3.3 |

### Results (custom PCB, 1.3)

| ID | Date | Phone / PC | Drive | Result | Notes | Run by | Reviewed by |
|---|---|---|---|---|---|---|---|
| P1 | 2026-12-03 | — | — | Pass | `13bc33a4…891c34f5` (current image, middle LED), matches the README. The 2026-11-25 result (`242274c7…eb65922`) was for the previous image. | Claude Code, for Samuel Luongo | |
| P2 | 2026-12-02 | Not recorded | — | Pass | | Samuel Luongo | |
| P3 | 2026-12-02 | Not recorded | Not recorded | Pass | | Samuel Luongo | Kevin Mikuta |
| P4 | 2026-12-02 | Not recorded | Not recorded | Pass | | Samuel Luongo | |
| P5 | — | iPhone 17e | PNY "ESD-USB" `TestDataset\` | Pass | Run to completion on the Teensy 4.1 development board (10 of 10 hashes, 2026-11-12 and 2026-11-29). The software is the same for the PCB, so a single hash is acceptable for P5 on the custom PCB to prove functionality. | Samuel Luongo | |
| P6 | Not recorded | iPhone | PNY "ESD-USB" `1GB.bin` | Pass | 1,000,000,000 bytes copied to the iPhone in about 30.17 s = **33.1 MB/s** (limit ≥ 20 MB/s). SHA-256 of the copy starts `a1f08a6fd9afad`, matching the reference `A1F08A6F…B81524F0`. | Samuel Luongo | |
| P7 | 2026-12-02 | Not recorded | Not recorded | Pass | | Samuel Luongo | |
| P8 | 2026-12-02 | Not recorded | Not recorded | Pass | | Samuel Luongo | |
| P9 control | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `ok_superfloppy` | Pass | Accepted: the drive appeared on the device. Shows the gadget works through the bridge. | Samuel Luongo | |
| P9 GPT | Not recorded (by 2026-12-03) | Not recorded | Real GPT drive | Pass | Rejected. | Samuel Luongo | |
| P9 NTFS | Not recorded (by 2026-12-03) | Not recorded | Real NTFS drive | Pass | Rejected. | Samuel Luongo | |
| P9 GPT (gadget) | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r6_gpt` | Pass | Rejected. Gadget stand-in (MBR entry type 0xEE), not a real GPT drive. | Samuel Luongo | |
| P9 NTFS (gadget) | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r9b_not_fat` | Pass | Rejected at once. Gadget stand-in (partition boot sector labelled NTFS), not a real NTFS drive. | Samuel Luongo | |
| P9 blank | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r4_no_signature` | Pass | Rejected at once. Sector 0 all zeros, no `55 AA`. | Samuel Luongo | |
| P9 damaged boot sector | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r5_bad_superfloppy` | Pass | Rejected at once. FAT12 boot sector with no partition table, claiming 1000 sectors on a 64-sector drive. | Samuel Luongo | |
| P9 HID+MSC gadget | 2026-12-02 | Not recorded | Pico HID+MSC test gadget | Pass | Rejected. | Samuel Luongo | |
| P9 keyboard | 2026-12-02 | Not recorded | USB keyboard | Pass | Rejected. | Samuel Luongo | |
| P9 network adapter | 2026-12-02 | Not recorded | USB network adapter | Pass | Rejected. | Samuel Luongo | |
| P9 4K blocks | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r2_block_4096` | Pass | Rejected at once. Reports 4096-byte blocks. | Samuel Luongo | |
| P9 sector 0 unreadable | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r3_sector0_read_fails` | Pass | Rejected after about 20 s, by the drive timeout (see the test log). Not shown on the device meanwhile. | Samuel Luongo | |
| P9 partition past the end | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r7_past_end` | Pass | Rejected at once. | Samuel Luongo | |
| P9 no partitions | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r8_no_partitions` | Pass | Rejected at once. MBR with `55 AA` and an empty table. | Samuel Luongo | |
| P9 partition unreadable | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r9a_partition_read_fails` | Pass | Rejected after about 20 s, by the drive timeout (see the test log). | Samuel Luongo | |
| P10 | 2026-12-02 | Not recorded | Not recorded | Pass | Checked visually, not with a meter: an accepted drive runs (5 V present); a rejected device loses power at once (2026-12-03 gadget LED). | Samuel Luongo | |
| P11 | 2026-12-03 | iPhone 17e, iPad (A16) | Bad-drive gadget `r10_stall` | Pass | Rejected after about 20 s. The gadget never answers a read. | Samuel Luongo | |
| P12 | 2026-12-01 | Not recorded | Not recorded | Pass | Peak 220 mA during a transfer (limit 250 mA); idle 170 mA. Firmware image and meter not recorded. | Kevin Mikuta | Samuel Luongo |
| P13 | | | | Blocked | The USB-C plug showed signs of fragility during testing; not run, to keep a working PCB for the other tests (SRS S3.3). | | |


## Test log

- **Old 8 KB FAT12 RAM test disk on iPhone:** the drive appeared, but tapping it
  froze the Files app. The SCSI record showed every command succeeded, and then
  iOS simply stopped. With the real FAT32 drive passed through, it opens
  normally. Conclusion: iOS didn't accept the tiny FAT12 test image. Read-only
  mode itself works on iOS.
- **Drive-side read speed (PNY 64 GB), per request size:**
  ```
  [bench]  4 KB requests: 18.6 MB/s  (899 ms total, 4096 reads, 219 us per request)
  [bench]  8 KB requests: 27.8 MB/s  (601 ms total, 2048 reads, 293 us per request)
  [bench] 16 KB requests: 32.9 MB/s  (509 ms total, 1024 reads, 497 us per request)
  ```
  The first run of the 4 KB stage after power-up measured 4.5 MB/s, probably
  the drive's cold start.
- **2026-10-23, after the 16 KB MSC buffer and the `main.cpp` split:** run
  by Samuel Luongo; reviewed by Fredy Perez (SRS S1.1, S1.4, S3.2).
  - iPhone transfer: SCSI record shows 1835 commands, all OK after the
    drive mounted, including 1809 READ(10). No writes attempted.
  - Drive-side speed unchanged (within noise):
    ```
    [bench]  4 KB requests: 18.4 MB/s  (908 ms total, 4096 reads, 221 us per request)
    [bench]  8 KB requests: 27.8 MB/s  (602 ms total, 2048 reads, 294 us per request)
    [bench] 16 KB requests: 32.8 MB/s  (510 ms total, 1024 reads, 498 us per request)
    ```
  - End-to-end (Windows, same 153.8 MB video, read to nowhere, not cached):
    9.26 s = **16.6 MB/s**, up from 13.1 s = 11.7 MB/s.
- **2026-11-04, read-ahead before/after (Windows):** run by Samuel
  Luongo; reviewed by Fredy Perez (both recorded 2026-11-30). 32 GB PNY USB 3.1 drive,
  FAT32 "ESD-USB", file `Team 4 Video Report Week 10.mp4` (355.1 MB). Each
  run read the whole file with `Get-FileHash` (SHA-256) right after
  reconnecting the Teensy, so nothing came from Windows' cache.
  | Run | Old firmware | Read-ahead firmware |
  |---|---|---|
  | 1 | 20.04 s, 17.7 MB/s | 11.65 s, 30.5 MB/s |
  | 2 | 20.14 s, 17.6 MB/s | 11.55 s, 30.7 MB/s |
  | 3 | 20.21 s, 17.6 MB/s | 11.64 s, 30.5 MB/s |
  | **Median** | **20.14 s, 17.6 MB/s** | **11.64 s, 30.5 MB/s** |
  - All six SHA-256 values match the file read with the drive plugged
    straight into the PC (`CAEB56EF…ACF4BAC8`; 3.64 s at 97.5 MB/s over
    USB 3, so not comparable with the bridge's USB 2 host port).
  - Read-ahead reaches 93% of the 32.8 MB/s drive-side ceiling.
  - Observed: after the drive had been plugged straight into the PC, Windows
    reported the bridge volume as "Full Repair Needed" (`fsutil`: dirty).
    The flag is stored on the drive, and the bridge can't write. The likely
    cause is the direct connection; this is not yet confirmed.
- **2026-11-12, fail-closed drive checks, drive unplugged on the phone:**
  phone model not recorded; PNY FAT32 "ESD-USB". SCSI record (`l`), 628
  commands:
  - Entries 0–45: the phone polled TEST UNIT READY ("medium not present")
    until the drive was presented. Entry 46 onwards: the drive was presented
    and browsed (552 READ(10), all OK). So the PNY drive passed the new
    checks.
  - After the drive was unplugged: the same READ(10) failed 13 times with
    "medium not present", then the phone sent nothing more. No stale data
    was served.
  - No INQUIRY after the unplug (or before entry 46): the phone never
    noticed the 50 ms disconnect/reconnect, and Files kept showing the
    drive. Fixed the same day: the bridge is now connected only while a
    drive is presented. Tested 2026-11-12 on Windows and the iPhone 17e
    (next entry).
- **2026-11-12, SRS tests on Windows and iPhone:** bridge firmware with the
  fix above; PNY USB 3.1 32 GB, FAT32 "ESD-USB"; HP Victus 15 (Windows 11
  Home 26300); iPhone 17e, iOS 27.2. Run and watched by Samuel Luongo;
  reviewed by Fredy Perez (recorded 2026-11-30).
  - Write attempts (Windows, through the bridge): create file, copy onto
    the drive, create folder, append, overwrite, rename, delete, change
    modified time, set read-only. All 9 refused ("The media is write
    protected"). Before and after: names, paths, sizes, created/modified/
    accessed times, attributes and SHA-256 identical, and the raw first 8 MB
    (boot sector, FATs, root directory) has the same SHA-256. The SCSI
    record (`c`) shows no WRITE command reached the bridge.
  - Windows re-mounted the drive 7 times in about 2 minutes (System log:
    disk event 51, "error ... during a paging operation"; the disk number
    went DR6 → DR13). The bridge stayed connected; every SCSI command
    succeeded and each cycle started with INQUIRY. Likely Windows failing
    to write to a dirty, write-protected volume. Not yet seen on a phone.
  - LED: solid with the drive idle, fast blink during a 30 s raw read
    (914 MB at 30.5 MB/s), solid after, slow blink with the drive unplugged.
  - Drive removal (Windows): unplugging the drive removed the bridge
    entirely (drive, USB device and serial port); plugging it back in
    brought D: back with identical files, without replugging the bridge.
    iPhone: ESD-USB disappeared and came back in about 1–2 s each way.
  - Direct connection: `chkdsk` (report only) found no problems; the dirty
    flag stays set. Wrote a test dataset to `TestDataset\`: 10 files
    (0 B to 1,000,000,000 B, 3 folder levels, a name with spaces and
    non-ASCII characters, one odd-second modified time). FAT32 stored
    10:00:03 as 10:00:04 (2 s precision). Ejected safely.
  - Dataset through the bridge (Windows): counts, names, paths, sizes,
    created and modified times and SHA-256 all match the direct-connection
    manifest. `1GB.bin` read in 34.70 s = 28.8 MB/s
    (`A1F08A6F…B81524F0`).
  - Dataset on the iPhone (Shortcuts "Generate Hash", SHA-256): all 10
    hashes match; created and modified dates match to the minute (Files
    shows no seconds). Copying `1GB.bin` to On My iPhone took 31.93 s =
    31.3 MB/s, and the copy's hash matches. A first try timed 11 s, which
    is above the bridge's 32.9 MB/s ceiling, so the phone was copying from
    its cache; the bridge was replugged before the timed run. Shortcut
    hash times (≤ 1 s) are not bridge timings: the file is copied in before
    the timer starts.
  - iPhone write attempts: Files shows the drive as read-only and offers no
    rename, delete, new folder or paste.
- **2026-11-15, rejection and drive removal (iPhone 17e, Pico HID+MSC test
  gadget):** run by Samuel Luongo; HID gadget rejection reviewed by Fredy
  Perez (both recorded 2026-11-30).
  - Rejecting the HID gadget put the Teensy into its bootloader (red LED,
    HalfKay `16C0:0478` on the PC) instead of the rejection. Cause and fix:
    CHANGELOG 2026-11-15 (`tusb_no_halt`).
  - 1 s disconnect/reconnect on drive removal: Files kept the removed drive.
    The phone session's SCSI record ends with `READ(10) x595 ok`; nothing
    after the unplug (no INQUIRY), so the phone never noticed the
    disconnect.
  - Current behaviour (disconnect on removal until the next drive, serial
    log after 3 s with no drive at power-up) reported working by Samuel
    Luongo. The individual results (removal time, drive plugged in after
    "no medium", the gadget's double blink) were not recorded.
- **Custom PCB bring-up (date not recorded, before 2026-11-19):** from the
  CHANGELOG and the field release README. The team's MCUXpresso LED blink
  image booted from flash on the PCB, and `BT_FUSE_SEL` was burned (boot
  switch 00 = flash, 01 = serial downloader). Not recorded: the date, who
  ran it, the fuse read-back values, and whether the PlatformIO
  `custom_board_blink` test was also run.
- **2026-11-19, field release 1.0 on the custom PCB:** from the field
  release CHANGELOG.
  - First try: `firmware_spt.bin` written with SPT. The board fell back to
    the serial downloader (the ROM rejected the image). Likely cause: SPT
    wrote the application-only bin at `0x60000000`, over the FCB and IVT.
  - Second try: `firmware_ivt.bin` (IVT at `0x60001000`), written with SPT
    using the same steps as the blink image. **It booted:** the first
    Teensy-core image to run on the board.
  - Not recorded: who ran it, what showed that it booted (LED pattern),
    and the image hash. Drive passthrough, write refusal, rejection and
    removal were not tested.
- **2026-11-25, version 1.3, PC checks only:** run by Claude Code at Samuel
  Luongo's request; reviewed by Samuel Luongo (recorded 2026-11-30).
  - Unit tests (`pio test -e native` in this folder, MSYS2 UCRT64 g++):
    **12 of 12 pass** in 2.0 s. They cover `fs_parse` only: boot sector
    type, sector size and volume size checks, the `55 AA` signature, and
    MBR entry fields. Not covered: the decisions in `drive_check.cpp`
    (GPT, partition at LBA 0 or past the end, no partitions, block size
    other than 512, 0 blocks) and the 20 s timeout in `passthrough.cpp`.
  - `Field Release 1.3 (custom PCB)`: `firmware_ivt.bin` (built 2026-11-25
    17:51) has SHA-256 `242274c7…eb65922`, matching its README (test P1).
  - No hardware test of 1.3 yet. Next: P2–P13 above.
- **Android, Samsung Galaxy A16 5G (date not recorded, before
  2026-11-29):** run by Fredy Perez; reviewed by Isaac Dube (recorded
  2026-11-30); PNY FAT32 "ESD-USB" drive. Firmware
  and Android version aren't copied here; Fredy Perez's documentation for
  this test is accepted as complete (team decision, 2026-12-03).
  - The drive appeared in Files in 4 s. OTG didn't need to be turned on.
  - SHA-256 of files copied to the phone and uploaded to Axon matched.
  - No writes and no file modifications were allowed.
  - LED showed the rejected, transferring and ready states.
  - Removing the drive made the phone show an error.
  - 1 GB uploaded to Axon in the browser at 18.87 MB/s. The upload is the
    bottleneck, so this doesn't measure the bridge. A timed copy to the
    phone's own storage is still needed for S2.2.
- **2026-11-27 and 2026-11-29, exFAT and a USB-C drive through an
  adapter:** field release 1.3 (Teensy 4.1); USB-C exFAT flash drive
  through a USB-C to USB-A adapter; iPhone 17e. Run by Samuel Luongo;
  reviewed by Fredy Perez (recorded 2026-11-30).
  - 2026-11-27: hashes matched; speed similar to the PNY FAT32 drive.
  - 2026-11-29: all 10 dataset files hash-matched. 1.01 GB copied in
    31.02 s = 32.6 MB/s.
  - Files showed the drive read-only, so no write could be attempted (the
    SCSI write-protect layer; the WRITE(10) refusal layer wasn't reached).
- **2026-11-29, S1.1 rejection set (SRS v2.2 test case 5):** field release
  1.3 (Teensy 4.1), iPhone 17e. Run by Samuel Luongo; reviewed by Fredy
  Perez (recorded 2026-11-30). Each drive layout was
  set up with diskpart and checked with `Get-Disk` before its test.
  - GPT drive (29.3 GB USB drive, GPT, one exFAT partition): rejected.
  - NTFS drive (same drive, MBR, one NTFS partition, type `0x07`):
    rejected.
  - Corrupted boot sector (same drive, MBR, one partition at sector 16384
    that was never formatted, so its boot sector is leftover data):
    rejected. The boot sector wasn't read back before the test. Zeroing the
    boot sector of a formatted volume from PowerShell was tried first;
    Windows refused the write, so nothing was changed.
  - USB keyboard: rejected.
  - USB-to-Ethernet adapter: rejected.
  - Each rejection: double blink, nothing appeared in Files.
  - Dropped: the blank-drive case. On this removable drive, Windows
    rewrites an MBR right after `diskpart clean`, so sector 0 can't be left
    blank without a disk editor.
- **2026-11-30, Pico HID+MSC gadget rejection, re-run:** field release 1.3
  (Teensy 4.1), iPhone 17e. Run by Samuel Luongo; reviewed by Fredy Perez.
  The gadget (a keyboard plus storage) was rejected. This replaces the
  2026-11-15 result, which wasn't written down.
- **2026-12-01, current draw during a transfer (S3.2, test P12):** custom
  PCB (corrected 2026-12-02; first recorded as the Teensy 4.1). USB power
  meter between the phone and the bridge. **Peak 220 mA** during a
  transfer, below the 250 mA limit. **Idle 170 mA** (drive in, no
  transfer), above the SRS idle limit of 50 mA; the firmware has no sleep
  mode. Run by Kevin Mikuta; reviewed by Samuel Luongo (SRS S3.2). Not
  recorded: the firmware image, the phone, the drive and the meter.
- **2026-12-02, custom PCB functional tests (P2, P3, P4, P7, P8, P10):**
  field release 1.3 (custom PCB). Run by Samuel Luongo. P3 reviewed by
  Kevin Mikuta (SRS S1.4 test case 1); reviewers for P2, P4, P7, P8 and
  P10 to be recorded. All passed: boot with no drive (P2), a drive accepted (P3),
  write attempts refused (P4), the LED during a transfer (P7), drive
  removal and reinsertion (P8), and the drive port's power (P10, judged
  visually). The phone, drive and timings aren't written down. P4's
  before/after comparison of file times and raw data isn't recorded.
- **P6, 1 GB copy to the iPhone (custom PCB):** run by Samuel Luongo;
  reviewer and date not recorded. `1GB.bin` copied in about 30.17 s = 33.1 MB/s; the
  copy's SHA-256 starts `a1f08a6fd9afad`, matching the reference. Faster
  than the Teensy's 32.6 MB/s (2026-11-29). P13 (handling) is blocked:
  the USB-C plug showed signs of fragility.
  P5 was run to completion on the Teensy 4.1 development board; the
  software is the same for the PCB, so a single hash is acceptable for P5
  on the custom PCB to prove functionality.
- **2026-12-02 and 2026-12-03, S1.1 rejection set on the custom PCB (P9):**
  field release 1.3 (custom PCB). Run by Samuel Luongo; reviewer to be
  recorded. Rejected: the Pico HID+MSC gadget, a USB keyboard and a USB
  network adapter (2026-12-02), and real GPT and NTFS drives (date not
  recorded, by 2026-12-03). Phone not recorded. The corrupted-boot-sector
  case was covered by the bad-drive gadget (next entry).
- **2026-12-03, bad-drive gadget on the custom PCB (P9, P11):** field
  release 1.3 (custom PCB), iPhone 17e and iPad (A16). Run by Samuel
  Luongo; reviewer to be recorded. Firmware: the current release image,
  `13bc33a4…891c34f5`. Power cut checked visually instead of with a meter:
  at each rejection the gadget's own LED went off immediately, showing its
  5 V had been removed.
  - The gadget is a Waveshare RP2350-Zero running
    `Downloads\bad-drive-gadget`: a storage-only fake drive (64-sector RAM
    disk, no keyboard or serial port) with one build per drive check. Each
    build breaks one check on purpose.
  - Control: `ok_superfloppy` (valid FAT12, no partition table) was
    accepted and appeared on the device.
  - Rejected at once: `r2_block_4096` (4096-byte blocks), `r4_no_signature`
    (blank sector 0), `r5_bad_superfloppy` (FAT12 claiming more sectors
    than the drive), `r6_gpt` (MBR entry 0xEE), `r7_past_end` (partition
    past the end), `r8_no_partitions` (empty MBR), `r9b_not_fat`
    (partition labelled NTFS).
  - Rejected after about 20 s: `r3_sector0_read_fails`,
    `r9a_partition_read_fails` and `r10_stall`. None appeared on the
    device while waiting.
  - Finding: a drive that refuses a read does so by stalling the endpoint.
    TinyUSB's host MSC driver (`msc_host.c`, data stage) doesn't clear
    the stall, so the read never completes and the drive checks can't
    reject it at once ("sector 0 read failed"). The 20 s drive timeout
    rejects it instead, so S1.1 constraint 4 ("cannot be read during the
    checks") is still met, 20 s later. Most real drives stall on a read
    error, so an unreadable drive is caught by the timeout in practice.
  - `r10_stall` is the method for P11, which was undecided.
- **2026-12-03, weight (S3.1):** the complete device, custom PCB in its
  enclosure with the adapter (full implementation), weighed **18.8 g**,
  under the 20 g limit, on the USF mechanical lab's scale (assumed
  calibrated). Weighed by Lucas Araujo Bianco; reviewed by Samuel Luongo.
- **2026-12-03, setup time and enclosure (S3.3 criteria 1 and 3):**
  custom PCB in its enclosure. Files accessible in about **36.24 s**
  from connecting (limit 60 s). The enclosure leaves both USB ports
  exposed and usable. Both run by Samuel Luongo. The enclosure check was
  reviewed by Kevin Mikuta; the timing was not reviewed (SRS
  S3.3). The phone isn't recorded.
- **PCB layout review (S2.2 test cases 1–3), date not recorded:** Kevin
  Mikuta reviewed the custom PCB layout for the 90 Ω differential pairs,
  consistent spacing, a continuous ground plane and routing
  discontinuities; reviewed by Lucas Araujo Bianco. Impedance was not
  measured.
- **Cost (S1.1 AC6, S1.2 TC4 and AC4), date not recorded:** Kevin Mikuta
  priced the unit at $55.58 and the chip, reviewed by Samuel Luongo. Chip
  price details: in the team's sourcing documentation (not in this
  repository).

## Executors and reviewers

Taken from the SRS v3.0 test case breakdown. One row per test group; where
the SRS names different people for parts of a group, they are split out.

| SRS item | What | Run by | Reviewed by |
|---|---|---|---|
| S1.1 TC1–5, AC1–5 | Drive detection, transfer, Teensy rejection set | Samuel Luongo | Fredy Perez |
| S1.1 AC6 | Unit price ($55.58) | Kevin Mikuta | Samuel Luongo |
| S1.2 TC1–3, AC1–3 | Both controllers, High-Speed, transfer rate | Samuel Luongo | Fredy Perez |
| S1.2 TC4, AC4 | Chip price | Kevin Mikuta | Samuel Luongo |
| S1.3 TC1–2 | TinyUSB build, enumeration | Samuel Luongo | Fredy Perez |
| S1.3 TC3, AC1–2 | Files accessed, both interfaces | Samuel Luongo | Fredy Perez |
| S1.4 TC1 | Custom PCB USB-C to the iPhone (P3) | Samuel Luongo | Kevin Mikuta |
| S1.4 AC1 | Detected over USB-C on the custom PCB (P3) | Samuel Luongo | Kevin Mikuta |
| S1.4 TC2–5, AC2, AC3, AC5 | Phone detection, FAT32/exFAT, files open, High-Speed | Samuel Luongo | Fredy Perez |
| S1.4 TC6, AC4 (iPhone) | Second phone: iPhone part | Samuel Luongo | Fredy Perez |
| S1.4 TC6, AC4 (Android) | Galaxy A16 5G | Fredy Perez | Isaac Dube |
| S2.1 | Sourcing (superseded) | — | — |
| S2.2 TC1–3 | PCB layout review | Kevin Mikuta | Lucas Araujo Bianco |
| S2.2 TC4 | Device detection and enumeration | Samuel Luongo | Kevin Mikuta |
| S2.2 TC5, AC4 | USB electrical tests (blocked) | — | — |
| S2.2 TC6 | USB identification (VID/PID) | Samuel Luongo | Not reviewed |
| S2.2 AC1–3 | High-Speed, 1 GB at ≥ 20 MB/s, hashes | Samuel Luongo | Fredy Perez |
| S3.1 TC1–3, AC1 | Weight, 18.8 g | Lucas Araujo Bianco | Samuel Luongo |
| S3.2 TC1 | Connected to a phone | Samuel Luongo | Fredy Perez |
| S3.2 TC2–3, AC1 | Current: idle 170 mA, peak 220 mA (P12) | Kevin Mikuta | Samuel Luongo |
| S3.2 AC3 | Runs from the phone's USB power alone (iPhone sessions) | Samuel Luongo | Fredy Perez |
| S3.2 TC4–5, AC2, AC4–6 | Sleep mode (blocked; not required by the sponsor, low priority) | — | — |
| S3.3 TC1, TC7, AC2 | Connection, USB-C adapter, no installation | Samuel Luongo | Fredy Perez |
| S3.3 TC2–6, AC4 | Handling test (P13, blocked: USB-C plug fragile) | — | — |
| S3.3 AC1 | Setup time, 36.24 s | Samuel Luongo | Not reviewed |
| S3.3 AC3 | Enclosure leaves both ports usable | Samuel Luongo | Kevin Mikuta |
| S4.1 TC1–4, AC2 | Write refusal, before/after, hashes, timestamps | Samuel Luongo | Fredy Perez |
| S4.1 AC1 | Names, paths, sizes (iPhone and PC) | Samuel Luongo | Fredy Perez |
| S4.1 AC1 (Android) | Galaxy A16 5G | Fredy Perez | Isaac Dube |
| S4.1 AC3, AC5 | Acquisition record (sponsor decision) | Samuel Luongo | Major Justin Ross (sponsor) |
| S4.1 AC4 | Metadata unchanged: Windows, iPhone, custom PCB (P4) | Samuel Luongo | Fredy Perez |
| S4.1 AC4 (Android) | Galaxy A16 5G | Fredy Perez | Isaac Dube |
| S4.2 TC1–4, AC1–3 | LED states | Samuel Luongo | Fredy Perez |
| S4.2 TC5 | LED against the state table | Samuel Luongo | Kevin Mikuta |
| S4.2 TC6 (Teensy) | Double blink on rejection | Samuel Luongo | Fredy Perez |
| S4.2 TC6 (custom PCB, P9) | Double blink on rejection | Samuel Luongo | To be recorded |
| S4.2 AC4–5 | Double blink distinct from idle: Teensy and custom PCB (P9) | Samuel Luongo | Fredy Perez |

Not in the SRS: the 2026-11-25 PC checks were run by Claude Code at
Samuel Luongo's request and reviewed by Samuel Luongo. P1 (2026-12-03)
was run by Claude Code for Samuel Luongo; reviewer not recorded. P7, P8,
P10 and P11 were run by Samuel Luongo; reviewers not recorded.

