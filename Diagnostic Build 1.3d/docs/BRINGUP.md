# Custom board bring-up (LED blink test)

Moved from the README on 2026-11-25. To flash the bridge firmware itself
onto the PCB, see the README, "Flashing" → "Custom PCB".

**Status (2026-12-03): bring-up is complete; this page is the record of
how it was done.** Since it was written, the flash chip changed from the
BY25Q16 to the W25Q16DV (DDD v2.1), `BT_FUSE_SEL` was burned (2026-11-19),
and the bridge firmware itself runs on the PCB (field release 1.3, flashed
as in `Field Release 1.3 (custom PCB)/README.md`). Notes below about the
BY25Q16, "no fuses yet" and untried steps describe the state at the time.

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
