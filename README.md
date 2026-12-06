# Evidence Bridge: the three builds (version 1.3)

USF CIS4910 Group 4. The Evidence Bridge sits between a citizen's flash
drive and a deputy's phone. The phone sees the drive's files **read-only**
and never talks to the drive directly.

The firmware is kept as three folders in this repository. This file explains
how they differ and which one to use. Each folder's own README has the full
details.

| Folder | Board | What it is |
|---|---|---|
| `Field Release 1.3 (custom PCB)` | The team's custom i.MX RT1062 PCB | **The release for the real device.** No serial port, no log, no diagnostic tools. |
| `Field Release 1.3 (Teensy 4.1)` | PJRC Teensy 4.1 (dev board) | The same release firmware, built for the dev board |
| `Diagnostic Build 1.3d` | Teensy 4.1 | Release firmware **plus** diagnostic tools (serial log, speed test, SCSI record). Also holds the full history, references and unit tests. **Never use it for evidence.** |

## Which one do I use?

- **Evidence handling, demos, SRS tests on the final device:** custom PCB
  field release.
- **Testing the release behaviour without the PCB:** Teensy 4.1 field
  release.
- **Finding out *why* something fails** (why a drive was rejected, what the
  phone sent, read speed): Diagnostic Build on the Teensy 4.1.
- **Unit tests, change history:** Diagnostic Build folder.

## At a glance

| | Custom PCB field | Teensy 4.1 field | Diagnostic 1.3d |
|---|---|---|---|
| Build environment | `field_pcb` | `field_teensy41` | `dev_teensy41` (also `dev_rwtest`, `custom_board_blink`, `native`) |
| File to flash | `.pio\build\field_pcb\firmware_ivt.bin` | `.pio\build\field_teensy41\firmware.hex` | `.pio\build\dev_teensy41\firmware.hex` |
| Image SHA-256 | `13bc33a4cbec73ef56205aab18109df2dbe85f5f36d8c3b0a8829d77891c34f5` | `2677f1eedba24998b1832fd9688894bd4d6352468d2d801593c8c656532bf8e5` | Not published (not a release) |
| Flashed with | NXP MCUXpresso Secure Provisioning Tool (SPT) | PlatformIO Upload -> Teensy Loader, Program button | PlatformIO Upload -> Teensy Loader, Program button |
| Version reported to the phone | 1.3 | 1.3 | 1.3d |
| Drive port | USB-A | 5-pin host header + USB-A host cable | 5-pin host header + USB-A host cable |
| Phone port | USB-C | micro-USB | micro-USB |
| Status LED | Middle LED, pad `GPIO_B1_09` | Orange LED, pin 13 | Orange LED, pin 13 |
| Drive power cut on rejection | Host 5 V switch, `GPIO_EMC_40` | Teensy host power | Teensy host power |
| Serial port and log | No | No | Yes, 115200 baud |
| Visible on PC/phone with no drive | No | No | Yes, after 3 s (for the log) |

## What all three do

All three folders contain the same `src/`, so the bridge behaves the same in
each. The Diagnostic Build only adds its tools from `diag/`.

1. With no drive, the bridge doesn't appear on the phone. The Diagnostic
   Build is the exception: it connects after 3 s so the log can be read.
2. A drive is plugged in. The bridge accepts it only if:
   - every USB interface it has is mass storage,
   - it uses 512-byte blocks,
   - it has an MBR partition table or none (GPT is rejected), and
   - every partition is a FAT12/16/32 or exFAT volume that fits on the drive.
3. An accepted drive appears on the phone read-only. Every write is refused.
4. A rejected drive has its power cut. The bridge stays disconnected until
   the bridge itself is unplugged. A drive that stops answering for 20 s is
   rejected the same way.
5. Removing the drive disconnects the bridge, so the phone drops the drive.

| LED | Meaning |
|---|---|
| Off | No power, or the firmware isn't running |
| Solid from power-up, no drive | Stuck in USB start-up |
| Slow blink (1 s) | Running, no drive |
| Solid | Drive plugged in: being checked (up to 20 s), or accepted and idle. A drive that fails the checks then switches to the double blink. |
| Fast blink | Phone reading the drive |
| Double blink | Drive **rejected**: unplug the bridge to reset |

## Building (all three)

The two field release images (`firmware_ivt.bin` for the custom PCB,
`firmware.hex` for the Teensy 4.1) are in the
repository, so they can be flashed without building. They are stored byte
for byte (`.gitattributes` marks `*.hex` and `*.bin` as binary), so a fresh
clone matches the hashes above on any OS. Everything else under each
`.pio\` folder is build output and isn't in the repository (`.gitignore`),
including the Diagnostic Build's image: build it before flashing.

1. Install **VS Code** and the **PlatformIO IDE** extension.
2. **File -> Open Folder...** and pick the build's folder. The Teensy core
   is pinned (`teensy@6.0.0`, Teensyduino 1.62), so every PC builds the same
   image.
3. **Build** (the check mark in the status bar), or `pio run -e <build
   environment>`.
4. For a field release, check the image against the hash above. Run the
   command from the build's folder:

   Custom PCB (`firmware_ivt.bin`):
   - Windows: `certutil -hashfile .pio\build\field_pcb\firmware_ivt.bin SHA256`
   - macOS: `shasum -a 256 .pio/build/field_pcb/firmware_ivt.bin`
   - Linux: `sha256sum .pio/build/field_pcb/firmware_ivt.bin`

   Teensy 4.1 (`firmware.hex`):
   - Windows: `certutil -hashfile .pio\build\field_teensy41\firmware.hex SHA256`
   - macOS: `shasum -a 256 .pio/build/field_teensy41/firmware.hex`
   - Linux: `sha256sum .pio/build/field_teensy41/firmware.hex`

## CPU clock speed

All three builds run the CPU at **600 MHz**, the Teensy default. Release 1.3
was tested at that speed, and the published hashes are for it.

| Board | Chip | Rated maximum | Speeds within the rating (MHz) |
|---|---|---|---|
| Teensy 4.1 | MIMXRT1062DVJ6 (commercial) | 600 MHz | **600 (current)**, 528, 450, 396, 240, 180, 150 |
| Custom PCB | MIMXRT1062CVJ5B (industrial), per the schematic | 528 MHz | 528, 450, 396, 240, 180, 150 |


**Where to change it:** `platformio.ini` in the build's folder. Add one line
under `board = ...`

The value is in Hz, so 150 MHz is `150000000`. Remove the line to go back to
600 MHz. The Teensy core sets the matching core voltage at start-up.

- The USB ports keep their own 480 MHz clocks. A lower CPU speed saves power
  but slows the internal bus that carries the data.

## Flashing

**Custom PCB:** follow `Field Release 1.3 (custom PCB)\README.md`,
"Flashing". In short: boot switch **01**, PCB on USB-C to the PC, SPT
workspace for the MIMXRT1062 with FlexSPI NOR (Winbond W25Q32JV template,
50 MHz, size `0x200000`), then write `firmware_ivt.bin` in the **Write
image** view. Set the switch back to **00** and power it up: slow blink.
- Don't use PlatformIO's Upload; Teensy Loader can't program the PCB.
- Don't write `firmware_spt.bin` at `0x60000000`.
- **If SPT asks to burn fuses, click Cancel** on the team's PCB. A newly
  assembled PCB needs one fuse burned first; that README explains which, and
  how `write_parameters.json` sets it.

**Teensy 4.1 (either build):** select the environment, click **Upload**,
then **press the Program button** on the Teensy. The board has Adafruit's
USB ID, so the upload can't reboot it into the bootloader by itself. The
Diagnostic Build can also be put into the bootloader by opening its serial
port at 134 baud, but only while it is connected.

## Keeping the three in step

- **A firmware fix must be made in all three folders.** Their `src/` and
  `lib/` are separate copies:
  - `src/` is identical in all three, except that the custom PCB adds
    `src/spt_vectors.c` (its flash layout).
  - `lib/` is identical in the two field releases. The Diagnostic Build's
    copy differs by design: TinyUSB's `msc_device.c`/`.h` add the SCSI trace
    hook (`CFG_TUD_MSC_TRACE`), which the field releases leave out. Keep it
    when copying a TinyUSB fix into the Diagnostic Build.
- Diagnostic code goes only in `Diagnostic Build 1.3d\diag\`, never in
  `src/`. The field releases must contain no diagnostic code.
- After a change, rebuild both field releases, update the hash in their
  READMEs and this one, and commit the two new images. They are the only
  build output kept in the repository.

## Testing

- **Unit tests** (drive-check parsing, on a PC): in `Diagnostic Build 1.3d`,
  run `pio test -e native`. Needs `g++` on the PATH (MSYS2). 12 of 12 passed
  on 2026-11-25.
- **Test procedures, results and SRS status:** in the team's SRS.

## Status (2026-12-03)

The software is complete.

| Build | Status |
|---|---|
| Custom PCB field 1.3 | **PCB tests pass (2026-12-01 to 2026-12-03):** boot, drive accepted, writes refused, 1 GB to the iPhone at 33.1 MB/s with matching hash, LED states, removal, the full S1.1 rejection set, every drive-check case (bad-drive gadget), the 20 s timeout, and current draw (220 mA peak). The handling test is on hold. |
| Teensy 4.1 field 1.3 | **Passes on the iPhone 17e (2026-11-26 to 2026-11-30):** drive shown, writes refused, all 10 dataset hashes match, exFAT and a USB-C drive, 32.6 MB/s, LED states, removal, the full S1.1 rejection set. Android (Galaxy A16 5G) tested on the Teensy 4.1 on 2026-11-18, with the development build: it already had the field behaviour (drive checks, write refusal, rejection) but was not yet organized into the field releases. Drive shown, writes refused, hashes match. Release 1.3 adds the block-size and 20 s timeout rejections; the read and write-refusal path is the same. |
| Diagnostic 1.3d | Builds; unit tests pass. |

## Known limitations (all builds)

- The checks cover the partition table and boot sectors only. The phone
  still reads the drive's own file tables and folders.
- GPT, NTFS, APFS and HFS+ drives are rejected. Reformat as FAT32 or exFAT
  with an MBR.
- The field builds can't show why a drive was rejected. Use the Diagnostic
  Build to find out.
- A device whose USB configuration descriptor is over 256 bytes is never
  set up: the LED keeps the slow blink and its power stays on, but nothing
  reaches the phone. Plain flash drives and USB SSDs use about 32–85 bytes;
  only composite devices (extra HID, hub or vendor interfaces) get that
  large, and those would be rejected anyway. Accepted: no risk to the drive
  or the evidence.
- The 20 s drive timeout assumes the phone waits 30 s per command. The
  iPhone's own timeout hasn't been measured.
- **Bad data from a short read.** A read the drive reports as successful
  isn't checked for length. A faulty or malicious drive that sends fewer
  bytes than asked but reports success has the rest filled from the 16 KB
  read-ahead buffer's leftover data: an earlier read of this drive, or of a
  drive plugged in earlier. Removing a drive resets the bridge but doesn't
  clear the buffer; unplugging the bridge does. The phone sees a successful
  copy. Normal drives don't do this, and nothing is ever written to the
  drive. Field procedure: unplug the bridge after each citizen's drive.
  Accepted (2026-12-05); not fixed in release 1.3.

  **Fix for the next release:** two lines in `src/passthrough.cpp`, in all
  three folders, then rebuild and publish new hashes.
  1. In `ahead_done_cb()`, fail a read whose status reply (CSW) reports
     missing data, so the phone gets a read error instead:
     `bool const ok = cb_data->csw->status == 0 && cb_data->csw->data_residue == 0;`
  2. In `disk_withdraw()`, clear the buffer when a drive is removed, so one
     drive's data can't reach the next drive's copy:
     `memset(s_ahead, 0, sizeof s_ahead);`

  Line 1 catches a drive that reports the shortfall. A drive that lies
  about it is still not caught, but line 2 limits that to the drive's own
  data.
- The USB vendor/product ID is still Adafruit's test ID (`0x239A`/`0xCAFE`).
- No secure boot: anyone with the board and the right tools can reflash it.

## Old folders

These are earlier versions. They are not in this repository; they are kept
for reference in `Downloads` on the original PC. Don't build or flash them:
`Field Release (OUT OF DATE)`, `Field Release 1.1 (OUT OF DATE)`,
`Field Release Devboard (OUT OF DATE)` and
`Field Release Devboard 1.1 (OUT OF DATE)`.
