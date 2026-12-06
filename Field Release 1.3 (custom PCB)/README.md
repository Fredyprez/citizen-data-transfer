# Evidence Bridge: Field Release 1.3 (custom PCB)

University of South Florida, CIS4910, Group 4. Sponsor: Pasco County
Sheriff's Office.

This is the firmware for the Evidence Bridge on the team's custom
i.MX RT1062 PCB. A citizen's flash drive plugs into the bridge's USB-A port;
the deputy's phone plugs into its USB-C port. The phone sees the drive's
files **read-only** and never talks to the drive directly.

This is the **field release**: no USB serial port, no log, and no
diagnostic tools. This folder holds only the source this build uses.

The firmware is kept as three folders with the same `src/`: this one,
`Field Release 1.3 (Teensy 4.1)`, and `Diagnostic Build 1.3d` (the same
firmware plus the diagnostic tools, with the full history). A
firmware fix must be made in all three.

| | |
|---|---|
| Version | 1.3 (reported to the phone in the drive's SCSI INQUIRY) |
| Board | The team's custom i.MX RT1062 PCB (W25Q16DV 2 MB flash) |
| Build environment | `field_pcb` |
| **File to flash** | **`.pio\build\field_pcb\firmware_ivt.bin`** |
| SPT write configuration | `write_parameters.json` (see "The write configuration" under Flashing) |
| Image SHA-256 | `13bc33a4cbec73ef56205aab18109df2dbe85f5f36d8c3b0a8829d77891c34f5` |
| Status | **Tested on the PCB, 2026-12-01 to 2026-12-03:** every test passes except the handling test, which is on hold. Software complete. |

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

| PCB port | Connects to |
|---|---|
| USB-C | The phone (powers the board and the drive) |
| USB-A | The flash drive |

### Status LED (the middle LED, pad GPIO_B1_09)

| LED | Meaning |
|---|---|
| Off | No power, or the firmware isn't running |
| Solid, from power-up, with no drive | Stuck in USB start-up |
| Slow blink (1 s) | Running, no drive |
| Solid | Drive plugged in: being checked (up to 20 s), or accepted and idle. A drive that fails the checks then switches to the double blink. |
| Fast blink | Phone reading the drive |
| Double blink | Drive **rejected**: unplug the bridge to reset |

## Building

The release image, `.pio\build\field_pcb\firmware_ivt.bin`, is in the
repository, so you can flash it without building. It is stored byte for
byte (`.gitattributes` marks `*.bin` as binary), so a fresh clone matches
the hash above on any OS. Nothing else under `.pio\` is in the repository,
including `firmware_spt.bin`: PlatformIO creates it when you build.

To build it yourself:

1. Install **VS Code** and its **PlatformIO IDE** extension.
   For flashing: NXP's **MCUXpresso Secure Provisioning Tool (SPT)**.
2. **File → Open Folder…** and pick this folder. Wait for PlatformIO to
   download its tools the first time (the Teensy core is pinned, so every PC
   builds the same image).
3. Click **Build** (✓ in the status bar), or run `pio run -e field_pcb`.
   This replaces the image above with your build.
4. Check the image against the hash above:
   - Windows: `certutil -hashfile .pio\build\field_pcb\firmware_ivt.bin SHA256`
   - macOS: `shasum -a 256 .pio/build/field_pcb/firmware_ivt.bin`
   - Linux: `sha256sum .pio/build/field_pcb/firmware_ivt.bin`

If you change the source, the hash changes: update it in this README and
the repository README, and commit the new `firmware_ivt.bin`.

## Flashing (MCUXpresso Secure Provisioning Tool)

Written against SPT 26.09 and its User Guide (§5.1.4.1 New workspace,
§5.1.7 Boot memory configuration, §5.3 Write image, §5.6 Flash Programmer).
Don't use PlatformIO's **Upload**: Teensy Loader can't program this board.

**The file:** `.pio\build\field_pcb\firmware_ivt.bin`. It is a "nopadding"
bootable image: it starts with the IVT (flash address `0x60001000`) and has
no FCB. SPT writes the FCB (the flash setup block at `0x60000000`) itself
from the boot memory settings below. Check the file's SHA-256 against the
table above first.

### The write configuration (`write_parameters.json`)

This file, in this folder, tells SPT which of the processor's one-time
fuses must be set when it writes the image. It is the configuration the team
used to flash the PCB. It does not contain the firmware or the flash memory
settings; those are set in steps 3 and 4.

| Entry | Value | Meaning |
|---|---|---|
| `CLOSE_HAB` | `fuse6`, value `0`, mask `0x0002` | Leaves `SEC_CONFIG` unburned. Secure boot stays off, so the board accepts this unsigned image. |
| `USER_OTP_CONFIG` | `fuse6`, value `0x0010`, mask `0x0010` | Requires `BT_FUSE_SEL` to be burned, so that boot switch position 00 starts the firmware from flash. |
| `image_start_addr_int` | `0x60002000` | Where the application starts. SPT uses this only for on-chip memory, so it has no effect here: `firmware_ivt.bin` is still written at `0x60001000`. |

Before writing, SPT reads the board's fuses and compares them with this
file:

- **The team's PCB:** `BT_FUSE_SEL` is already burned. SPT reports that all
  fuses match, and burns nothing.
- **A newly assembled PCB:** `BT_FUSE_SEL` is not burned yet. SPT asks for
  confirmation, then burns it. **This is permanent.**

### 1. Put the board in the serial downloader

Boot switch: **00** runs the firmware from flash (once `BT_FUSE_SEL` is
burned); **01** starts NXP's serial downloader, for writing firmware.

1. Unplug the board from everything. Set the boot switch to **01**.
2. Plug the board's USB-C into the PC. Windows sees the NXP ROM loader
   (VID/PID `1FC9:0135`).

### 2. New Workspace dialog (File → New Workspace…), once

| Field | Set it to |
|---|---|
| Workspace | A new, empty folder, e.g. `C:\Users\<you>\secure_provisioning\evidence_bridge_pcb` |
| Connection | Click **Refresh**, then pick the USB device (`1FC9:0135`). If it isn't listed, leave **None**; it can be set later from the toolbar. |
| Search processor | `1062` |
| Processor tree | **i.MX RT Crossover MCUs → i.MX RT1060 → MIMXRT1062** |
| Source executable image | Leave **empty**. The image is chosen in the Write image view (step 4). |
| MCUboot bootloader image | Unchecked |
| Profile | **Default configuration** |
| Boot device | **FlexSPI NOR** (`flex-spi-nor`) |

Click **Create**.

### 3. Main window toolbar, once per workspace

- **Boot mode / boot type:** **Unsigned**.
- **Connection (via):** USB, the `1FC9:0135` device.
- **Life cycle:** leave it as it is (open / develop). Don't change it.
- **Boot memory (from):** click it. In the Boot Memory Configuration dialog:
  - Boot memory type: **FlexSPI NOR – simplified**.
  - Predefined template: **Winbond W25Q32JV** (the closest Winbond quad
    SPI part; our chip is the 2 MB W25Q16DV), then change:
  - **Max frequency: 50 MHz** (the template says 133 MHz).
  - **Memory size: `0x200000`** (2 MB).
  - Leave the rest as the template has it: device type QuadSPI SDR NOR,
    query pads 1, command pads 1, quad mode setting not configured, misc
    mode disabled, option 1 no. Together these are the option word
    **`0xC0000002`**.
  - Click **Test the configuration** (board connected, switch 01). It
    should pass the read test and the bootloader test. Then **OK**.

### 4. Write the image (Write image view)

1. Open the **Write image** view.
2. **Uncheck "Use built image".**
3. **Image path:** browse to `.pio\build\field_pcb\firmware_ivt.bin` in this
   folder.
4. **Additional input files:** find the write parameters file, click
   **Import**, and choose `write_parameters.json` from this folder.
5. Click **Write image**. SPT checks the fuses, loads its flashloader,
   configures the flash, and writes the FCB at `0x60000000` and the image at
   `0x60001000`.
6. If SPT asks to confirm an irreversible operation (burning fuses):
   - **The team's PCB: click Cancel.** Its fuse is already burned, so this
     prompt should not appear.
   - **A newly assembled PCB:** continue only if the one fuse listed is
     `BOOT_CFG1` (index `0x6`) with value `0x10`, which is `BT_FUSE_SEL`.
     For anything else, click **Cancel**. Never burn `SEC_CONFIG` (value
     `0x2`): the board would then refuse this unsigned firmware for good.

*Fallback, if the Write image view won't accept the file:* **Tools → Flash
Programmer**, target memory **Boot memory**, click **Configure**. Set
**Address** to `0x60001000`, **Load…** `firmware_ivt.bin` (a .bin loads at
the address given), tick **Auto erase** and **Auto verify**, click
**Write**. This erases from `0x60001000` up only, so the FCB from an earlier
flash stays in place. It does not write an FCB, so it only works on a board
that already booted an earlier image.

### 5. Run it

1. Unplug the board. Set the boot switch to **00**.
2. Power it from a phone (or a PC). The LED should start a **slow blink**
   (running, no drive).
3. Plug in a FAT32 or exFAT drive: the LED goes **solid** and the phone's
   Files app shows the drive, read-only.

If the LED stays off, the board isn't booting from flash: set the switch
back to 01 and flash again. A bad image can't brick the board. Don't burn
any other fuses. Don't write `firmware_spt.bin` at `0x60000000`: it lands
on top of the FCB and IVT, and the board falls back to the serial
downloader.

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
| `src/spt_vectors.c`, `ld/imxrt1062_spt.ld`, `scripts/spt_bin.py` | The flash layout SPT expects |
| `write_parameters.json` | SPT's write configuration: the fuses the board needs |
| `PCB/` | The board's KiCad schematic, layout and footprints, and the Gerber files |
| `Custom PCB Enclosure.stl` | The 3D-printable enclosure for the board. Dimensions are in millimetres. |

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
  and nothing is ever written to the drive. Field procedure: unplug the
  bridge after each citizen's drive. Accepted (2026-12-05); the planned fix
  is in the repository README.
- The USB vendor/product ID is still Adafruit's test ID (`0x239A`/`0xCAFE`).
- Secure boot (HAB) isn't set up: anyone with the board and NXP's tools can
  reflash it.

## Licenses

- TinyUSB and Adafruit TinyUSB Arduino: MIT
  (`lib/Adafruit_TinyUSB_Arduino/LICENSE`).
- Teensyduino core (downloaded by PlatformIO): MIT-style; keep its notice
  with any copy of the core.
- Outside sources and what was taken from each: `REFERENCES.md` in the
  `Diagnostic Build 1.3d` folder.
