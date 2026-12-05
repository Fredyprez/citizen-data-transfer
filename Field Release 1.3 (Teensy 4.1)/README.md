# Evidence Bridge: Field Release 1.3 (Teensy 4.1)

Firmware for the USF CIS4910 Group 4 Evidence Bridge on a PJRC Teensy 4.1. A
citizen's flash drive plugs into the bridge's USB host header (with a USB-A host cable); the deputy's
phone plugs into its micro-USB port. The phone sees the drive's files
**read-only** and never talks to the drive directly.

This is the **field release**: no USB serial port, no log, and no
diagnostic tools. This folder holds only the source this build uses.

The firmware is kept as three folders with the same `src/`: this one,
`Field Release 1.3 (custom PCB)`, and `Diagnostic Build 1.3d` (the same
firmware plus the diagnostic tools, with the full history). A
firmware fix must be made in all three.

| | |
|---|---|
| Version | 1.3 (reported to the phone in the drive's SCSI INQUIRY) |
| Board | a PJRC Teensy 4.1 |
| Build environment | `field_teensy41` |
| **File to flash** | **`.pio\build\field_teensy41\firmware.hex`** |
| Image SHA-256 | `2677f1eedba24998b1832fd9688894bd4d6352468d2d801593c8c656532bf8e5` |
| Status | **Tested, 2026-11-26 to 2026-11-30:** passes on the iPhone 17e, including the full S1.1 rejection set. Android (Galaxy A16 5G) tested on the Teensy 4.1 on 2026-11-18, with the development build: it already had the field behaviour (drive checks, write refusal, rejection) but was not yet organized into the field releases. Drive shown, writes refused, hashes match. Release 1.3 adds the block-size and 20 s timeout rejections; the read and write-refusal path is the same. Software complete. |

## What it does

1. With no drive plugged in, the bridge does not appear on the phone at all.
2. A drive is plugged in. The bridge accepts it only if:
   - every USB interface it has is mass storage (a "drive" that is also a
     keyboard, network adapter or anything else is rejected),
   - it uses 512-byte blocks,
   - it has an MBR partition table or none (GPT is rejected), and
   - every partition is a FAT12/16/32 or exFAT volume that fits on the drive.
3. An accepted drive appears on the phone as a read-only USB drive. Every
   write is refused; nothing is ever written to the drive.
4. A rejected drive has its power cut, and the bridge stays disconnected
   from the phone until the bridge itself is unplugged. A drive that stops
   answering is rejected the same way: a read that takes over 20 s, or
   checks that haven't finished 20 s after the drive was plugged in.
5. Removing the drive disconnects the bridge from the phone, so the phone
   drops the drive. The next accepted drive reconnects it.

### Connections

| Teensy 4.1 port | Connects to |
|---|---|
| micro-USB | The phone (powers the board and the drive) |
| 5-pin USB host header, with a USB-A host cable | The flash drive |

### Status LED (the Teensy's orange LED, pin 13)

| LED | Meaning |
|---|---|
| Off | No power, or the firmware isn't running |
| Solid, from power-up, with no drive | Stuck in USB start-up |
| Slow blink (1 s) | Running, no drive |
| Solid | Drive plugged in: being checked (up to 20 s), or accepted and idle. A drive that fails the checks then switches to the double blink. |
| Fast blink | Phone reading the drive |
| Double blink | Drive **rejected**: unplug the bridge to reset |

## Building

The release image, `.pio\build\field_teensy41\firmware.hex`, is in the
repository, so you can flash it without building. It is stored byte for
byte (`.gitattributes` marks `*.hex` as binary), so a fresh clone matches
the hash above on any OS. Nothing else under `.pio\` is in the repository:
PlatformIO creates it when you build.

To build it yourself:

1. Install **VS Code** and its **PlatformIO IDE** extension.
2. **File → Open Folder…** and pick this folder. Wait for PlatformIO to
   download its tools the first time (the Teensy core is pinned, so every PC
   builds the same image).
3. Click **Build** (✓ in the status bar), or run `pio run -e field_teensy41`.
   This replaces the image above with your build.
4. Check the image against the hash above:
   - Windows: `certutil -hashfile .pio\build\field_teensy41\firmware.hex SHA256`
   - macOS: `shasum -a 256 .pio/build/field_teensy41/firmware.hex`
   - Linux: `sha256sum .pio/build/field_teensy41/firmware.hex`

If you change the source, the hash changes: update it in this README and
the repository README, and commit the new `firmware.hex`.

## Flashing

1. Plug the Teensy's micro-USB into the PC.
2. Click **Upload** (→ in the status bar). Teensy Loader opens.
3. **Press the Program button on the Teensy.** The field build has no USB
   serial port, so the upload can't put the board into its bootloader by
   itself. Teensy Loader then writes the firmware and restarts the board.
   If the PC shows "error writing", press Program again.
4. Unplug from the PC, plug the drive into the host header, and plug the
   Teensy into a phone.

No PlatformIO? Open Teensy Loader yourself, **File → Open HEX File**, pick
`.pio\build\field_teensy41\firmware.hex`, turn on **Auto**, and press the
Program button.

## Code

| File | What it does |
|---|---|
| `src/main.cpp` | `setup()` and `loop()`: calls each module |
| `src/host_side.cpp` | The flash drive side: accepts mass storage only, identifies the drive, rejects it |
| `src/drive_check.cpp`, `src/fs_parse.cpp` | The drive checks (partition table and boot sectors) |
| `src/passthrough.cpp` | What the phone sees: the drive, read-only, with a 16 KB read-ahead; write refusal; the 20 s timeout |
| `src/device_side.cpp` | The phone side (USB device) |
| `src/connection.cpp` | When the bridge is connected to the phone; cuts a rejected drive's power |
| `src/status_led.cpp`, `src/board.cpp` | The LED, and the board's pins |
| `src/config.h` | The version and names reported to the phone |
| `lib/Adafruit_TinyUSB_Arduino/` | The USB stack (TinyUSB) with the team's Teensy 4 port (changes marked `TEENSY4 PORT`) |
| `include/teensy_usb_disabled_fix.h` | Works around a Teensyduino 1.62 bug |


## Known limitations

- The phone still reads the drive's own file system. The checks cover the
  partition table and boot sectors only, not file tables or folders.
- GPT, NTFS, APFS and HFS+ drives are rejected. Reformatting as FAT32 or
  exFAT with an MBR fixes this.
- The reason for a rejection can't be seen; the LED only double-blinks.
- A device whose USB configuration descriptor is over 256 bytes is never
  set up: the LED keeps the slow blink and its power stays on, but nothing
  reaches the phone. Plain flash drives and USB SSDs use about 32–85 bytes;
  only composite devices (extra HID, hub or vendor interfaces) get that
  large, and those would be rejected anyway. Accepted: no risk to the drive
  or the evidence.
- The 20 s drive timeout assumes the phone waits 30 s for each command, as
  Linux/Android and macOS do. The iPhone's own timeout hasn't been measured.
- A read the drive reports as successful isn't checked for length. A faulty
  or malicious drive that sends fewer bytes than asked but reports success
  has the rest filled from the read-ahead buffer's leftover data: an earlier
  read of this drive, or of a drive plugged in earlier without unplugging
  the bridge. The phone sees a successful copy. Normal drives don't do this,
  and nothing is ever written to the drive. Accepted (2026-12-05).
- The USB vendor/product ID is still Adafruit's test ID (`0x239A`/`0xCAFE`).
- Anyone with the board can reflash it with the Program button.

## Licenses

- TinyUSB and Adafruit TinyUSB Arduino: MIT
  (`lib/Adafruit_TinyUSB_Arduino/LICENSE`).
- Teensyduino core (downloaded by PlatformIO): MIT-style; keep its notice
  with any copy of the core.
- Outside sources and what was taken from each: `REFERENCES.md` in the
  `Diagnostic Build 1.3d` folder.
