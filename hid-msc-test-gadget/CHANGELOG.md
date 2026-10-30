# Changelog

## 2026-10-29 - Demo auto-runs, slower typing

- The demo now runs automatically once per connection, a few seconds
  after the host mounts the gadget (`AUTO_RUN_SETTLE_MS`, default 4000),
  instead of waiting for a BOOTSEL press. BOOTSEL still re-runs it.
- Increased the delay after opening Notes (2000 -> 3500 ms) and after the
  new-note shortcut (1000 -> 1500 ms), so GUI n lands after Notes has
  finished launching and a new note actually opens.
- The final line is now typed one character at a time with a 100 ms
  pause between keys (`type_string_slow`), for a slower, dramatic effect.

## 2026-10-28 - Project created

- Started from the earlier `Downloads/RP2350 Ducky` draft, which is left
  unchanged.
- Retargeted to the Waveshare RP2350-Zero (`board = waveshare_rp2350_zero`)
  and moved `main.cpp` into `src/`.
- Replaced the `LED_BUILTIN` heartbeat with WS2812 status on GPIO16
  (Adafruit NeoPixel). The RP2350-Zero has no plain LED.
- If the host enumerated the device before `setup()`, it now
  re-enumerates, so MSC + HID appear.
- Added a `TinyUSBDevice.task()` poll for cores that need it.
- MSC read/write callbacks now bounds-check the whole transfer, not just
  the first LBA.
- `README.TXT` now has a fixed 2026-01-01 timestamp. Before, the date was
  zero, which is invalid.
- Added `pico-ducky/payload.dd` for the stage 1 smoke test.
- Made all source and docs ASCII-only.
