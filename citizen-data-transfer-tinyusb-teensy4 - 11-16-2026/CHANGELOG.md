# Changelog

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
