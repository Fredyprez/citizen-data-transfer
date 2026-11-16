# Citizen Data Transfer — TinyUSB Teensy 4 port (Option B)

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

**2026-11-04: read-ahead added** (see below) and tested on Windows: 1.73×
faster, file contents unchanged. iPhone 17e (2026-11-12): 1 GB copied in
31.93 s (31.3 MB/s), hash matches.

**2026-11-09: suspicious drives are rejected** (see below). Not yet tested
on hardware.

**2026-11-12: the drive checks fail closed.** The phone sees a drive only
after every check passes; a failed check read or an unsupported format
rejects it. The PNY FAT32 drive passes (Windows and iPhone, 2026-11-12);
rejecting a bad drive is not yet tested on hardware.

This project runs **TinyUSB on both USB controllers** of the Teensy 4.1's
i.MX RT1062:

| Port | Connector | Role | Connects to |
|---|---|---|---|
| rhport 0 / USB1 | micro-USB | TinyUSB **device** | phone |
| rhport 1 / USB2 | 5-pin host header | TinyUSB **host** | flash drive |

This meets SRS S1.3 (TinyUSB handles USB on both interfaces) and removes
USBHost_t36 and the 2020 vjmuzik fork entirely.

## What the firmware does (`src/main.cpp`)

- **Host side:** identifies the flash drive and logs its VID/PID, SCSI
  inquiry strings, capacity, partition layout and filesystem type.
- **Device side:** presents that drive to the phone/PC block for block,
  **read-only**, plus a USB serial port for the log. Phone reads are served
  from the flash drive with **read-ahead**: the drive is read in 16 KB pieces,
  and while one piece goes to the phone, the drive is already reading the
  next one (`src/device_side.cpp`). Reads past the end of the drive are
  refused. Writes are refused in two layers:
  1. the SCSI write-protect bit tells the host the medium is read-only;
  2. any write command that arrives anyway is rejected.

  The firmware only ever sends *read* commands to the flash drive.
- **Removing the drive disconnects the bridge.** The bridge connects once a
  drive is presented. With no drive since power-up, it also connects after
  3 s (showing "no medium", with its serial log). When the drive is
  removed, the bridge disconnects and stays disconnected until the next
  drive passes the checks, so the phone drops the drive like a removed USB
  stick. An iPhone ignored a 50 ms (2026-11-12) and a 1 s (2026-11-15)
  disconnect/reconnect and kept the removed drive in Files.
  A drive plugged in while the bridge shows "no medium" is announced by a
  1 s disconnect/reconnect. A phone that neither polls for a medium change
  nor notices that may not see it; replug the bridge.
- **Only 512-byte-block drives** are presented. Drives with larger blocks
  (up to 4096 bytes) fail the sector-size check below and are rejected.
  Any other block size is logged and the drive is not presented.
- **Checks every drive before the phone sees it** (`src/drive_check.cpp`).
  The checks fail closed: the drive is presented only after all of them
  pass, and until then the phone/PC sees "no medium".
- **Rejects suspicious drives.** The bridge cuts the drive's power and
  disconnects from the phone/PC if:
  - the device on the host port is anything other than plain mass storage
    (for example, also a keyboard/HID), or its descriptor list is malformed
    (`src/host_side.cpp`). This is checked before TinyUSB sets the device
    up, so the storage of a rejected device never mounts;
  - a check read fails (sector 0 or a partition's boot sector);
  - sector 0 has no boot signature (blank or unformatted drive);
  - the drive is GPT (MBR type 0xEE), or its MBR has no partitions;
  - an MBR partition starts at sector 0 or runs past the end of the drive
    (all 4 are checked);
  - a volume isn't FAT12/16/32 or exFAT (for example NTFS, APFS, HFS+, an
    extended partition, or a FAT volume without its usual type label);
  - a FAT/exFAT boot sector doesn't use 512-byte sectors, or its volume is
    bigger than its partition (or the drive, with no partition table).

  The log line `REJECTED: <reason>` gives the reason. It stays that way
  until the bridge is unplugged. The LED double-blinks (two short flashes
  every second).

**This is a prototype, not the final security design.** The phone still
parses the flash drive's own filesystem. That leaves the filesystem-parser
attack surface discussed in the design notes. A synthesized volume would
remove it; that work is on hold until it has been discussed with the sponsor.

**Serial monitor commands** (115200 baud, any terminal):
| Key | Action |
|---|---|
| `b` | Drive read speed test (16 MB each at 4, 8 and 16 KB per read). Phone/PC reads wait while it runs, and may time out. |
| `l` | SCSI command record from the **previous** power-up (e.g. the phone session) |
| `c` | SCSI command record from **this** power-up |

**LED** (pin 13):
| LED | Meaning |
|---|---|
| off | no power / no firmware |
| solid from power-up, no drive | stuck in USB startup |
| slow blink | running, no drive |
| fast blink | data being read |
| solid | drive present, idle |
| double blink (two short flashes every second) | drive rejected; unplug the bridge to reset |

`src/scsi_trace.*`: records every SCSI command the phone/PC sends (merged
runs, with failures and error codes) and saves it to the Teensy's EEPROM, so a
phone session can be read back later on a PC. This is how the iPhone problem
with the old test disk was diagnosed.

### Build environments

| Env | Use |
|---|---|
| `teensy41_tinyusb` | **The bridge.** Read-only passthrough. |
| `teensy41_tinyusb_rwtest` | Diagnostic only: serves the old 8 KB FAT12 RAM test disk, writable. Never for evidence. |

## What's in `lib/Adafruit_TinyUSB_Arduino`

The current **Adafruit TinyUSB Arduino 3.7.7** (commit `1b73172`, Sept 2026),
which bundles TinyUSB at `hathach/tinyusb@dcd2a4bd` (0.20.x). On top of that:

### Added (new files)

- `src/portable/chipidea/ci_hs/` and `src/portable/ehci/`: TinyUSB's
  RT1062 device and host drivers, taken from the **same** TinyUSB commit
  (`dcd2a4bd`) so they match the bundled core exactly. Adafruit doesn't ship
  these because no Adafruit-supported board uses them.
- `src/arduino/ports/teensy4/`: the new port, in the same shape as the
  existing `stm32`, `rp2040` and other ports.
  - `Adafruit_TinyUSB_teensy4.cpp`:
    - Clock/PHY bring-up for USB1 (adapted from Teensyduino's `usb_init()`) and USB2 (adapted from USBHost_t36's `begin()`). Both are code already proven on this board.
    - **Teensy 4.1 host-port 5V switch** (GPIO_EMC_40). Without it the flash drive gets no power.
    - Interrupt routing: USB1 goes to TinyUSB port 0, USB2 to port 1.
    - Chip-unique serial number, and reboot-to-bootloader.
    - `yield()` override that services both stacks.
  - `tusb_config_teensy4.h`: device CDC+MSC and host MSC only. Host hub
    support is off, so one device at a time on the untrusted port.
  - `teensy4_nxp_compat.h`: maps the ~15 NXP-SDK names the drivers use onto
    the Teensy core's own register definitions.

### Patched upstream files (each marked `TEENSY4 PORT`)

List them with `grep -rln "TEENSY4 PORT" lib/`.

| File | Change |
|---|---|
| `tusb_config.h` | Select the teensy4 config. |
| `common/tusb_mcu.h`, `portable/chipidea/ci_hs/ci_hs_imxrt.h`, `portable/ehci/ehci.c` | Include the compat header instead of `fsl_device_registers.h` when building under Teensyduino. |
| `portable/ehci/ehci.c` | **Speed fix:** set the host controller's interrupt threshold to *immediate*. It resets to 1 ms, which added ~1 ms to each of the 3 transfers in every mass-storage command (measured: 4 KB reads went from 1.3 to 4.5 MB/s, 3.0 ms to 0.9 ms per request). The device driver already does this. |
| `portable/ehci/ehci.c` | **Safety check:** refuse single transfers larger than one qTD can describe (~16–20 KB) instead of silently failing. A 32 KB read failed on hardware before this. |
| `class/msc/msc_device.c`, `msc_device.h` | Diagnostic hook `tud_msc_trace_cb()`, called once per SCSI command. A weak no-op unless an application defines it; used by `scsi_trace.cpp`. |
| `arduino/msc/Adafruit_USBD_MSC.cpp` | Answer **MODE SENSE(10)** with the write-protect bit. TinyUSB only answers MODE SENSE(6), so a host asking with (10) couldn't tell the drive is read-only. |
| `arduino/Adafruit_TinyUSB_API.h` | Declare optional `TinyUSB_Port_InitHost()` and `TinyUSB_Port_SetHostVbus()`. Don't set `TINYUSB_NEED_POLLING_TASK` for Teensy, since `yield()` does it. |
| `arduino/Adafruit_USBH_Host.cpp` | Call `TinyUSB_Port_InitHost()` (if the port has one) before `tusb_init()`. Other ports are unaffected. |
| `arduino/Adafruit_USBD_CDC.cpp` | Also treat 134 baud (Teensy's reboot signal) as "enter bootloader". |
| `arduino/cdc/Adafruit_USBH_CDC.cpp` | **Upstream bug fix:** the file was guarded by `CFG_TUH_MSC` instead of `CFG_TUH_CDC`, so it fails to build when host CDC is off. |

### Teensy core workarounds (project level, core itself untouched)

Teensyduino 1.62 doesn't build with "No USB" (`USB_DISABLED`) out of the box.
This also means the previous option-2 package could never have linked.

1. `yield.cpp` calls an undeclared `serialEvent()`. Fixed by the force-included
   `include/teensy_usb_disabled_fix.h`.
2. The crash handler in `startup.c` calls `usb_isr()`, which doesn't exist.
   The port provides a no-op one, so a crash still reboots after 8 s as normal.

## How to use / test

**You need:**
- the Teensy 4.1
- a USB host cable for the 5-pin header
- a FAT32 or exFAT flash drive, with an MBR or no partition table (GPT
  drives are rejected)
- a PC, and/or a USB-C phone with a USB-C to micro-USB cable

1. **Upload.** In VS Code, select **`env:teensy41_tinyusb`** first (other
   projects also have a `teensy41` env). Then press the Teensy's **Program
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

## Custom board bring-up (LED blink test)

`env:custom_board_blink` builds a tiny test program
(`bringup/blink/blink.cpp`) for the team's custom RT1062 board. It is not
the bridge firmware. It blinks the top LED (pad `GPIO_B1_08`) and the middle
LED (pad `GPIO_B1_09`) alternately, every 0.5 s. If it blinks after a power
cycle, the chip, its clocks, the LED wiring, the flash chip and its boot
header all work. It also proves the path the bridge firmware will take:
built with PlatformIO, written with NXP's tools.

It is built as a **Teensy 4.0**, because both have 2 MB of flash, so the
boot header and memory layout match. Teensy Loader can't program the custom
board: it has no Teensy bootloader chip.

**1. Build and convert to a raw binary.** The `.hex` already starts with the
RT1062 boot header (flash config block at `0x60000000`, IVT at `0x60001000`):
```
pio run -e custom_board_blink
%USERPROFILE%\.platformio\packages\toolchain-gccarmnoneeabi-teensy\bin\arm-none-eabi-objcopy -I ihex -O binary .pio\build\custom_board_blink\firmware.hex blink.bin
```

**2. Write it to the flash** with MCUXpresso Secure Provisioning (SPT) or
`blhost`, with the board in serial-downloader mode on USB-C:
- Write the image at **`0x60000000`** with SPT's Flash Programmer
  (Tools → Flash Programmer). It loads `firmware.hex` directly, at the
  address stored in the file, so the `.bin` is only needed for `blhost`.
  Don't use SPT's "build bootable image" flow: it adds a second boot header.
  (Not yet tried with a Teensy-built image.)
- Configure the flash as quad SPI NOR with option word **`0xC0000002`**
  (auto-detect via SFDP, 50 MHz). The last digit is the clock; SPT's RT1060
  table gives 2 = 50 MHz, 6 = 100 MHz, and 7 = 120 MHz. NXP's default
  `0xC0000007` is above the BY25Q16's 100 MHz limit. The BY25Q16's QE bit is
  off from the factory, and the Teensy boot header doesn't set it. The
  auto-detect is expected to set it (not yet confirmed). QE is non-volatile,
  so this is needed only once.
- Unsigned image. **No fuses yet** (step 3).

The same with `blhost`:
```
blhost -u 0x15A2,0x0073 -- fill-memory 0x2000 4 0xC0000002
blhost -u 0x15A2,0x0073 -- configure-memory 9 0x2000
blhost -u 0x15A2,0x0073 -- flash-erase-region 0x60000000 0x10000
blhost -u 0x15A2,0x0073 -- write-memory 0x60000000 blink.bin
```
(`blhost` talks to NXP's flashloader. In serial-downloader mode, load it
first with `sdphost`, or let SPT do it.)

**3. Boot from flash.** On a new chip, both switch positions start the
serial downloader:
- BOOT_MODE 01 (switch on) is always the serial downloader.
- BOOT_MODE 00 (switch off) boots as the fuses say. Until the `BT_FUSE_SEL`
  fuse is burned, that also means the serial downloader.

So the board **can't boot from flash** until `BT_FUSE_SEL` is burned. That
is the plan in the DDD. After it, switch off boots from flash and switch on
still starts the serial downloader, so the board can always be reflashed.
- Burning a fuse is **permanent**. Burn `BT_FUSE_SEL` only. Write the
  flash (step 2) and check it first.
- `BT_FUSE_SEL` is bit 4 of fuse word `0x460`, which is OTP index `0x06` in
  `blhost`. **The same word holds `SEC_CONFIG[1]` at bit 1.** Writing `0x2`
  there closes the chip, and a closed chip only runs signed images; this one
  isn't signed. The value must be exactly `00000010`.
- With the boot device fuses (index `0x05`, bits 4–7) left at 0, the chip
  boots from FlexSPI serial NOR, which matches the board. NXP's SD card
  example sets `0x05` to `0x40` instead. These locations are confirmed in
  NXP's fuse map shipped with SPT (see REFERENCES §8).

With the board switched on (serial downloader) and the flashloader running
(as in step 2):
```
blhost -u 0x15A2,0x0073 -- efuse-read-once 0x05
blhost -u 0x15A2,0x0073 -- efuse-read-once 0x06
```
Both should read 0 on a new chip. If either isn't 0, stop and find out why.
```
blhost -u 0x15A2,0x0073 -- efuse-program-once 0x06 00000010
blhost -u 0x15A2,0x0073 -- efuse-read-once 0x06
blhost -u 0x15A2,0x0073 -- read-memory 0x401F4460 4
```
The read-back should be `0x10`, and the shadow register `10 00 00 00`. The
data is hex with no `0x` prefix in NXP's `blhost.exe`; SPSDK's Python
`blhost` takes numbers with `0x`. SPT can burn the same fuse by name from
its fuse view. Check what it is about to write before confirming.

Then set the switch off and power-cycle it.

| What you see | Meaning |
|---|---|
| The two LEDs alternate every 0.5 s | **Pass.** Note which LED is lit first: right after boot the middle LED's pin is high and the top's is low. That tells you whether a high pin turns an LED on. |
| Both LEDs stay off | Not booting from flash. Check that `BT_FUSE_SEL` is burned and the switch is off, then suspect the QE bit or the flash config block. |
| One LED lit, never changes | The program started but stopped after `setup()`. |
| Blinks, then the board restarts every few seconds | Probably the board's watchdog (`GPIO_AD_B0_12` in the DDD); the test doesn't feed it. |

It also starts the Teensy core's normal USB serial on USB-C, so a running
board should appear on the PC as a Teensy serial port (VID 16C0). That's an
extra check that USB1 works.

**Optional check before burning the fuse:** in MCUXpresso IDE, build NXP's
LED example to run **from RAM** (not flash), with the pins changed to
`GPIO_B1_08`/`GPIO_B1_09` on GPIO2. Load and start it over USB-C in
serial-downloader mode (SPT, or `sdphost` write-file and jump-address). If
it blinks, the chip, clocks and LEDs work without touching the flash or the
fuses. The PlatformIO blink test can't do this: the Teensy core builds only
images that run from flash.

If the PlatformIO test doesn't boot from flash but the IDE example does, the
problem is in the Teensy core build. If neither works, it's the board or
the flash setup.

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
- **2026-10-23, after the 16 KB MSC buffer and the `main.cpp` split:**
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
- **2026-11-04, read-ahead before/after (Windows):** 32 GB PNY USB 3.1 drive,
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
  Home 26300); iPhone 17e, iOS 27.2. Run and watched by Samuel Luongo.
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
  gadget):**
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

## Known gaps / next steps

- **Passthrough exposes the drive's own filesystem to the phone.** It protects
  against BadUSB (the phone only ever talks to the Teensy), but not against
  a maliciously crafted filesystem. A synthesized read-only volume would
  close this gap. **On hold** until discussed with the sponsor.
- **Drive checks are basic.** They catch a device that isn't plain storage,
  unsupported formats and crude filesystem damage only. Only the partition
  table and each volume's boot sector are read. The FAT tables, directories
  and exFAT's boot checksum and allocation bitmap are not, so a carefully
  crafted filesystem can keep the checked fields valid. Overlapping
  partitions are not checked.
- **Strict format rules turn away some legitimate drives.** GPT disks
  (common on large drives and Mac-formatted sticks), NTFS/APFS/HFS+,
  extended partitions, and exFAT with sectors larger than 512 bytes (the
  spec allows up to 4096) are all rejected. Reformatting the drive as
  FAT32 or exFAT with an MBR fixes it.
- **The rejection reason can't be seen in the field.** The LED double-blinks
  on a rejection, but the serial log with the reason goes over the phone/PC
  connection that is cut.
- **Speed.** The phone side hands data over in pieces of up to 16 KB (was
  4 KB), which raised end-to-end speed from 11.7 to 16.6 MB/s. Read-ahead
  (2026-11-04) now overlaps the drive read with the transfer to the phone:
  30.5 MB/s on Windows, against a drive-side ceiling of 32.8 MB/s. Phone
  speed not yet measured.
- **No timeout for a drive that stops answering.** The old read code gave
  up after 5 s. With read-ahead, a drive that never answers leaves the
  phone's read waiting until the drive is unplugged.
- **Drive read responses are not fully checked.** TinyUSB's host side only
  looks at the drive's pass/fail status. It doesn't check that all the
  requested data arrived, so a faulty drive could pass off a short read as
  good.
- **Read errors are reported to the phone as "medium not present".** That's
  TinyUSB's default for any failed read. The SCSI standard uses "LBA out of
  range" or "unrecovered read error", and "medium not present" may make the
  phone think the drive was removed.
- **Development VID/PID.** The board enumerates with Adafruit's test VID/PID
  (`0x239A`/`0xCAFE`). A fielded device needs its own IDs.
- **Upstream sync.** To update the Adafruit library later, re-vendor it,
  re-apply the `TEENSY4 PORT` patches, and re-copy `ci_hs/` and `ehci/` from
  the TinyUSB commit named in Adafruit's "update tinyusb core to commit …" log
  message.
