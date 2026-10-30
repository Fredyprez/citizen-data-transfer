# HID + MSC Composite Test Gadget

A bench test instrument for the USB airgap intermediary (Evidence Bridge).
It stands in for a hostile drive: it presents a USB Mass Storage
interface and a HID keyboard at the same time. The intermediary should
pass the storage through read-only and drop the keyboard.

This project is fully separate from the Teensy firmware. Nothing here is
flashed to, or shared with, the intermediary.

Hardware: Waveshare RP2350-Zero (its USB-C port is the native USB device
port and plugs straight into an iPhone 15+).

## Two stages

1. **pico-ducky (HID only), smoke test.** This confirms that iOS accepts
   the keyboard and that the intermediary blocks a device that is only HID.
   - Flash the CircuitPython UF2 for `waveshare_rp2350_zero`.
   - Copy the pico-ducky (dbisu) files to CIRCUITPY.
   - Copy `pico-ducky/payload.dd` from this folder to CIRCUITPY.
2. **Composite MSC + HID firmware (`src/main.cpp`), the real test.** It
   shows that the intermediary passes storage while dropping HID.

## What the firmware does

- It enumerates as MSC (a 16-sector FAT12 RAM disk named `TEST GADGET`
  that holds one `README.TXT`), as a HID boot keyboard, and as a CDC
  serial port for debug. The phone ignores the serial port.
- `README.TXT` has a fixed timestamp (2026-01-01 00:00), so its metadata
  is deterministic for before/after comparison.
- The WS2812 status LED is red when not mounted, green when mounted and
  idle, and blue while the demo runs.
- The demo runs **automatically** a few seconds after the host mounts the
  gadget (`AUTO_RUN_SETTLE_MS`, default 4000). That window is to unlock
  the phone and approve "Allow accessory?". Pressing **BOOTSEL** re-runs
  it on demand.
- The demo is: Spotlight (GUI SPACE), then "Notes", then Enter, then a
  new note (GUI n), then it types, slowly and one character at a time,
  `I had strings, but now I'm free. There are no strings on me...`
- Nothing is sent or exfiltrated.

## Test plan

**Direct (gadget to phone):**
1. Unlock the phone, plug the gadget in, and approve "Allow accessory?".
   Record this prompt, since it is the iOS defense layer.
2. A few seconds later the demo runs on its own: Notes should open and
   the line should be typed. (BOOTSEL re-runs it if the UI lagged.)
3. Record the enumerated interfaces. Expect MSC + HID (+ CDC).

**Through the intermediary (gadget to intermediary to phone):**
1. Plug the gadget in through the intermediary (the demo auto-runs).
2. Expected: the phone shows read-only storage only, with no keyboard.
   Notes does not open and nothing is typed.
3. Record the interface list on the phone side. Expect MSC only.
4. Separately, hash `README.TXT` (or the whole volume) on both sides and
   confirm hash-in == hash-out.

The evidence is the interface list before and after. The typed line only
shows a person that HID got through on the direct run.

## Build and flash

```
pio run                  # build
# hold BOOT, plug in, release -> mounts as RP2350
pio run -t upload        # or copy .pio/build/rp2350zero/firmware.uf2 to it
pio device monitor       # debug serial, 115200
```

## Caveats

- **iPhone keyboard shortcuts are unreliable.** App launch from a hardware
  keyboard (GUI SPACE / GUI n) works reliably on iPadOS but is spotty on
  iPhone. Fallback: open Notes and tap into a note by hand, then delete
  the Spotlight and GUI n steps in `run_demo()`.
- If the sequence runs ahead of the UI, tune the `delay()` values.
- The phone must use the US keyboard layout.
- The disk is tiny FAT12 (8 KB). Hosts differ in how they handle very
  small FAT12 volumes. If the phone will not mount it directly, check
  that first, before testing through the intermediary.
- The RAM disk can be written, but writes go to RAM only and are lost at
  power-off.
- Test only on your own bench hardware, with documented sponsor
  authorization.

## Files

- `platformio.ini`: build config (arduino-pico core, Adafruit TinyUSB, NeoPixel).
- `src/main.cpp`: the firmware (MSC RAM disk, HID keyboard, demo).
- `pico-ducky/payload.dd`: the stage 1 DuckyScript payload.
- `CHANGELOG.md`: the change log.
