# Evidence Bridge: Diagnostic Build 1.3d

USF CIS4910 Group 4. The Evidence Bridge firmware (a **read-only USB bridge**
between a citizen's flash drive and a deputy's phone) **plus the diagnostic
tools**, for development and testing on a **Teensy 4.1**.

**This is not a field release. Never use it for evidence handling.** The
field releases are separate folders with no diagnostic code:
`Field Release 1.3 (Teensy 4.1)` and `Field Release 1.3 (custom PCB)`.

| Port | Teensy 4.1 | Role | Connects to |
|---|---|---|---|
| USB1 (rhport 0) | micro-USB | TinyUSB **device** | the phone/PC (and the serial log) |
| USB2 (rhport 1) | 5-pin host header | TinyUSB **host** | the flash drive |

**Status (2026-12-03):** builds; software complete. Same firmware
behaviour as field release 1.3, plus the tools below. The field releases
were tested on the Teensy 4.1 and the custom PCB.

## Builds

| Environment | What it is |
|---|---|
| `dev_teensy41` | **The diagnostic build:** the bridge plus USB serial log, serial commands, speed test, SCSI record. Reports version **1.3d** to the phone. |
| `dev_rwtest` | Serves an 8 KB **writable** RAM test disk instead of the drive, to check whether a phone's trouble is caused by the read-only flag. The flash drive is never written. |
| `custom_board_blink` | Bring-up LED test for the custom PCB, not the bridge ([docs/BRINGUP.md](docs/BRINGUP.md)). |
| `native` | PC unit tests for the drive checks' parsing: `pio test -e native` (needs `gcc`/`g++` on the PATH, e.g. from MSYS2). |

## Building and flashing

Nothing under `.pio\` is in the repository: build before you flash. The
first `pio test -e native` also downloads the Unity test framework, so it
needs internet access.

1. Install **VS Code** and its **PlatformIO IDE** extension.
2. **File → Open Folder…** and pick this folder.
3. Pick `env:dev_teensy41` in the blue status bar, then **Build** (✓) or
   **Upload** (→). Teensy Loader opens.
4. **Press the Program button on the Teensy.** Auto-reboot can't find the
   board, because it enumerates with Adafruit's VID/PID. If the PC shows
   "error writing", press Program again.
   *No-button alternative:* open the serial port at **134 baud** and close
   it; the board reboots into its bootloader. Not available after a
   rejection or after a drive was removed (the bridge is disconnected).

## The diagnostic tools (`diag/`)

**Serial log and commands** (`diag/console.cpp`). Open the serial port in any
terminal at 115200 baud. With no drive, the bridge connects after 3 s so the
log can be read. A status line prints every 5 s; the drive checks log each
step, and a rejection logs `REJECTED: <reason>`.

| Key | Action |
|---|---|
| `b` | Drive read speed test (16 MB each at 4, 8 and 16 KB per read). Phone/PC reads wait while it runs, and may time out. |
| `l` | SCSI command record from the **previous** power-up (e.g. the phone session) |
| `c` | SCSI command record from **this** power-up |

**SCSI record** (`diag/scsi_trace.*`): every command the phone/PC sends is
saved to the Teensy's EEPROM, so a phone session can be read back later: use
the bridge on the phone, plug it into the PC, type `l`.

**RAM test disk** (`diag/ramdisk.cpp`, `dev_rwtest`).

How they plug in: `src/addons.h` has four hooks (begin, task, drive busy,
drive removed) that do nothing by default; `diag/addons_diag.cpp` connects
the tools to them. `src/` itself never names a diagnostic tool, so it is the
same code as the field releases.

## What the firmware does

Identical to the field releases, except that the bridge also connects with
no drive (after 3 s) for the serial log. See the field release README for
the full behaviour, the rejection rules and the LED. In short: the drive is
checked before the phone sees it; an accepted drive appears read-only; a
rejected drive (not plain storage, not 512-byte blocks, GPT, not FAT/exFAT,
malformed, or not answering for 20 s) has its power cut and the LED
double-blinks until the bridge is unplugged.

| LED (pin 13) | Meaning |
|---|---|
| Off | No power, or the firmware isn't running |
| Solid from power-up, no drive | Stuck in USB start-up |
| Slow blink (1 s) | Running, no drive |
| Fast blink | Data being read (or the speed test) |
| Solid | Drive plugged in: being checked (up to 20 s), or accepted and idle. A drive that fails the checks then switches to the double blink. |
| Double blink | Drive **rejected**: unplug the bridge to reset |

## Code map

| File | Job |
|---|---|
| `src/main.cpp` | `setup()` and `loop()`: calls each module |
| `src/config.h` | `kBlockSize`; names and version reported to the phone; `BRIDGE_LOG`, `BRIDGE_ATTACH_WITHOUT_DRIVE_MS` |
| `src/log.h` | `LOG()`: a serial log line when `BRIDGE_LOG` is on |
| `src/addons.h/.cpp` | Hooks for the diagnostics, with do-nothing defaults |
| `src/board.h/.cpp` | LED, drive power, USB port numbers (Teensy 4.1 or custom PCB) |
| `src/host_side.h/.cpp` | The flash drive (USB2): accepts mass storage only, identifies the drive; `drive_reject()` |
| `src/drive_check.h/.cpp` | The checks' drive reads and their order |
| `src/fs_parse.h/.cpp` | MBR and FAT/exFAT boot sector parsing; unit-tested on a PC |
| `src/disk.h`, `src/passthrough.cpp` | What the phone sees: the drive, read-only, with read-ahead; write refusal; the 20 s timeout |
| `src/device_side.h/.cpp` | The phone/PC side (USB1) |
| `src/connection.h/.cpp` | When the bridge is connected; the rejection power cut |
| `src/status_led.h/.cpp` | The LED pattern |
| `diag/` | The diagnostic tools (above) |
| `lib/Adafruit_TinyUSB_Arduino/` | TinyUSB plus the team's Teensy 4 port ([docs/TINYUSB-PORT.md](docs/TINYUSB-PORT.md)) |
| `include/` | A Teensyduino 1.62 workaround |
| `bringup/`, `test/` | Blink test; unit tests |

**Keeping the three folders in step.** This folder and the two field
release folders hold separate copies of `src/` and `lib/`. A fix to the
firmware must be made in all three. Diagnostic code goes in `diag/` only,
never in `src/`, so `src/` stays identical to the field releases' (the
custom PCB adds only `src/spt_vectors.c`, its flash layout). This folder's
`lib/` differs by design: TinyUSB's `msc_device.c`/`.h` here add the SCSI
trace hook (`CFG_TUD_MSC_TRACE`, marked `TEENSY4 PORT`), which the field
releases leave out. Keep that hook when copying a TinyUSB fix in.

## Known gaps

- The phone still parses the drive's own file system; the checks read only
  the partition table and boot sectors. A synthesized volume is on hold
  until discussed with the sponsor.
- GPT, NTFS, APFS and HFS+ drives are rejected.
- A device whose USB configuration descriptor is over 256 bytes is never
  set up (slow blink, power stays on, nothing reaches the phone). Plain
  drives use about 32–85 bytes; only composite devices get that large, and
  those would be rejected anyway. Accepted: no risk to the drive or the
  evidence.
- The iPhone's own command timeout hasn't been measured (the 20 s drive
  timeout assumes 30 s). To measure it, delay the RAM test disk's read reply
  and see in the SCSI record when the iPhone gives up.
- A read the drive reports as successful isn't checked for length (all
  three builds: the code is in the shared `src/passthrough.cpp` and
  TinyUSB's `msc_host.c`). A short read reported as successful is filled
  from the read-ahead buffer's leftover data, which can come from a drive
  plugged in earlier without unplugging the bridge. Accepted (2026-12-05).
  Read errors the drive does report reach the phone as "medium not present".
- A drive that refuses a read by stalling (as most do) isn't rejected at
  once: TinyUSB's host driver doesn't clear the stall, so the read never
  finishes and the 20 s drive timeout rejects the drive instead
  (2026-12-03, bad-drive gadget).
- Adafruit's test VID/PID (`0x239A`/`0xCAFE`); no secure boot.

## More documents

[CHANGELOG.md](CHANGELOG.md), [REFERENCES.md](REFERENCES.md),
[docs/BRINGUP.md](docs/BRINGUP.md),
[docs/TINYUSB-PORT.md](docs/TINYUSB-PORT.md).

## Licenses

TinyUSB and Adafruit TinyUSB Arduino: MIT
(`lib/Adafruit_TinyUSB_Arduino/LICENSE`). The RAM test disk image is from
Adafruit's msc_ramdisk example: MIT. Teensyduino core: MIT-style.
