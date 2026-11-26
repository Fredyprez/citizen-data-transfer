# The TinyUSB Teensy 4 port (`lib/Adafruit_TinyUSB_Arduino`)

Moved from the README on 2026-11-25. What was added to and changed in the
vendored Adafruit TinyUSB Arduino library, and why.

The current **Adafruit TinyUSB Arduino 3.7.7** (commit `1b73172`, Sept 2026),
which bundles TinyUSB at `hathach/tinyusb@dcd2a4bd` (0.20.x). On top of that:

## Added (new files)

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

## Patched upstream files (each marked `TEENSY4 PORT`)

List them with `grep -rln "TEENSY4 PORT" lib/`.

| File | Change |
|---|---|
| `tusb_config.h` | Select the teensy4 config. |
| `common/tusb_mcu.h`, `portable/chipidea/ci_hs/ci_hs_imxrt.h`, `portable/ehci/ehci.c` | Include the compat header instead of `fsl_device_registers.h` when building under Teensyduino. |
| `portable/ehci/ehci.c` | **Speed fix:** set the host controller's interrupt threshold to *immediate*. It resets to 1 ms, which added ~1 ms to each of the 3 transfers in every mass-storage command (measured: 4 KB reads went from 1.3 to 4.5 MB/s, 3.0 ms to 0.9 ms per request). The device driver already does this. |
| `portable/ehci/ehci.c` | **Safety check:** refuse single transfers larger than one qTD can describe (~16–20 KB) instead of silently failing. A 32 KB read failed on hardware before this. |
| `class/msc/msc_device.c`, `msc_device.h` | Diagnostic hook `tud_msc_trace_cb()`, called once per SCSI command. A weak no-op unless an application defines it; used by `diag/scsi_trace.cpp`. Since 2026-11-25 every part of it is inside `#if CFG_TUD_MSC_TRACE` blocks, set only by dev builds; the field release export removes those blocks. |
| `arduino/msc/Adafruit_USBD_MSC.cpp` | Answer **MODE SENSE(10)** with the write-protect bit. TinyUSB only answers MODE SENSE(6), so a host asking with (10) couldn't tell the drive is read-only. |
| `arduino/Adafruit_TinyUSB_API.h` | Declare optional `TinyUSB_Port_InitHost()` and `TinyUSB_Port_SetHostVbus()`. Don't set `TINYUSB_NEED_POLLING_TASK` for Teensy, since `yield()` does it. |
| `arduino/Adafruit_USBH_Host.cpp` | Call `TinyUSB_Port_InitHost()` (if the port has one) before `tusb_init()`. Other ports are unaffected. |
| `arduino/Adafruit_USBD_CDC.cpp` | Also treat 134 baud (Teensy's reboot signal) as "enter bootloader". |
| `arduino/cdc/Adafruit_USBH_CDC.cpp` | **Upstream bug fix:** the file was guarded by `CFG_TUH_MSC` instead of `CFG_TUH_CDC`, so it fails to build when host CDC is off. |
| `Adafruit_TinyUSB.h`, `arduino/Adafruit_TinyUSB_API.cpp`, `arduino/Adafruit_USBD_Device.cpp`, `arduino/ports/teensy4/Adafruit_TinyUSB_teensy4.cpp` | **Field builds:** let device CDC be off (`CFG_TUD_CDC=0`, no USB serial port). The C API header is included directly, and the CDC-only code (serial task, IAD class, `tud_cdc` calls) is skipped. Added 2026-11-19. |
| `arduino/ports/teensy4/Adafruit_TinyUSB_teensy4.cpp` | **Custom PCB:** the host 5 V switch (`GPIO_EMC_40`) is also driven with `-DCUSTOM_PCB`; on the PCB that pad is the TPD3S014's enable. Added 2026-11-19. |

## Teensy core workarounds (project level, core itself untouched)

Teensyduino 1.62 doesn't build with "No USB" (`USB_DISABLED`) out of the box.
This also means the previous option-2 package could never have linked.

1. `yield.cpp` calls an undeclared `serialEvent()`. Fixed by the force-included
   `include/teensy_usb_disabled_fix.h`.
2. The crash handler in `startup.c` calls `usb_isr()`, which doesn't exist.
   The port provides a no-op one, so a crash still reboots after 8 s as normal.

