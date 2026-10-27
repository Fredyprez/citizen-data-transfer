# Citizen Data Transfer — TinyUSB Teensy 4 port (Option B)

**Status (2026-09-30): read-only passthrough bridge working on hardware.**
With a flash drive in the Teensy 4.1's host port, the drive's files appear on
the connected phone or PC, read-only:

| Verified | Result |
|---|---|
| Windows | Drive visible with its real files. Writes refused ("The media is write protected"). High-Speed link. |
| iPhone (USB-C, Files app) | Drive opens and its files are readable. |
| End-to-end read speed (Windows) | 153.8 MB video in 9.26 s = **16.6 MB/s** (16 KB MSC buffer; was 13.1 s = 11.7 MB/s at 4 KB) |
| Drive-side read speed (Teensy only) | up to **32.8 MB/s** at 16 KB per read |

Test drive: PNY 64 GB USB 3.1, MBR, FAT32 volume "ESD-USB".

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
  **read-only**, plus a USB serial port for the log. Every phone read becomes
  a read from the flash drive. Writes are refused in two layers:
  1. the SCSI write-protect bit tells the host the medium is read-only;
  2. any write command that arrives anyway is rejected.

  The firmware only ever sends *read* commands to the flash drive.
- **Reconnects** to the phone whenever the drive is plugged in or removed. At
  power-up it waits up to 3 s for a drive before connecting. Phones don't
  necessarily poll for a new drive; the iPhone trace showed no polling at all.
- **Only 512-byte-block drives** are presented. Others are logged and refused.

**This is a prototype, not the final security design.** The phone still
parses the flash drive's own filesystem. That leaves the filesystem-parser
attack surface discussed in the design notes. The planned next step presents a
synthesized volume instead.

**Serial monitor commands** (115200 baud, any terminal):
| Key | Action |
|---|---|
| `b` | Drive read speed test (16 MB each at 4, 8 and 16 KB per read). Phone/PC reads may fail while it runs. |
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
- a FAT32 or exFAT flash drive
- a PC, and/or a USB-C phone with a USB-C to micro-USB cable

1. **Upload.** In VS Code, select **`env:teensy41_tinyusb`** first (other
   projects also have a `teensy41` env). Then press the Teensy's **Program
   button** when PlatformIO asks: auto-reboot won't find the board, because
   it enumerates with Adafruit's VID/PID, not PJRC's.
   *No-button alternative:* open the Teensy's serial port at **134 baud** and
   close it. The board reboots into the bootloader and Teensy Loader programs
   it (verified working).
2. **PC, no drive.** Windows shows "USF-G4 Evidence Bridge" as *No Media*.
   The serial log prints `[status] device mounted (high speed), drive none`.
   **"high speed" confirms the 480 Mbps link (S1.2).**
3. **Plug the flash drive into the Teensy.** The Teensy reconnects, and the
   drive's volume appears with its files, **read-only**. Creating a file is
   refused. The log shows `drive present, serving it READ-ONLY`.
4. **Phone.** Plug the Teensy (with the drive in it) into the phone. After
   ~3–5 s the drive appears in Files → Browse under its own volume name.

**If something fails, send back:**
- which step failed
- the serial log
- the SCSI record: type `l` on the PC after a failed phone session
- what Windows Device Manager shows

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

## Known gaps / next steps

- **Passthrough exposes the drive's own filesystem to the phone.** It protects
  against BadUSB (the phone only ever talks to the Teensy), but not against
  a maliciously crafted filesystem. **Next milestone:** a synthesized
  read-only exFAT volume plus a SHA-256 manifest file.
- **Speed.** The phone side now hands data over in pieces of up to 16 KB
  (was 4 KB), which raised end-to-end speed from 11.7 to 16.6 MB/s. Each
  piece is still a separate drive read with no overlap. Async reads plus
  read-ahead should move the result closer to the 32.8 MB/s drive-side
  ceiling.
- **Development VID/PID.** The board enumerates with Adafruit's test VID/PID
  (`0x239A`/`0xCAFE`). A fielded device needs its own IDs.
- **Upstream sync.** To update the Adafruit library later, re-vendor it,
  re-apply the `TEENSY4 PORT` patches, and re-copy `ci_hs/` and `ehci/` from
  the TinyUSB commit named in Adafruit's "update tinyusb core to commit …" log
  message.
