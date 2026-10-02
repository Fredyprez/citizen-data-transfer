# References

Every outside source this project took code or data from, and what was taken
from each. Sources were consulted on 2026-09-30.

Three kinds of use are distinguished:
- **Copied:** files included verbatim (or with the marked `TEENSY4 PORT` patches).
- **Adapted:** code rewritten into this project's files, based on the source.
- **Data / confirmed:** facts checked against the source; no code taken.

---

## 1. Adafruit TinyUSB Arduino library

**Source:** https://github.com/adafruit/Adafruit_TinyUSB_Arduino
**Obtained by:** `git clone`, commit `1b7317255f7127b816fad7913ffaeb7fd416ace3`
(2026-09-04, release 3.7.7 + 1 commit)
**License:** MIT, Copyright (c) 2019 Ha Thach for Adafruit Industries
(`lib/Adafruit_TinyUSB_Arduino/LICENSE`)

**Copied:**
- The entire `src/` tree, `LICENSE` and `library.json`, into
  `lib/Adafruit_TinyUSB_Arduino/`. Nine of these files carry small patches
  marked `TEENSY4 PORT` (plus two of the TinyUSB files in §2, eleven in
  total); the list is in `README.md`, or run
  `grep -rl "TEENSY4 PORT" lib/`.
- `examples/MassStorage/msc_ramdisk/ramdisk.h` → `src/ramdisk.h`: the 8 KB
  FAT12 test disk image containing `README.TXT`.

**Adapted:**
- `examples/MassStorage/msc_ramdisk/msc_ramdisk.ino`: the read, write and
  ready callbacks and the `Adafruit_USBD_MSC` setup calls in `src/main.cpp`
  follow this example.
- `src/arduino/ports/stm32/Adafruit_TinyUSB_stm32.cpp` and
  `tusb_config_stm32.h`: used as the template for the structure of the new
  `ports/teensy4/` files (which port functions to implement, and the config
  layout).

**Data / confirmed:**
- The repo's commit log message *"update tinyusb core to commit
  https://github.com/hathach/tinyusb/commit/dcd2a4bd0f005835d3edc193309ef3484cd9c8b3"*
  (Adafruit commit `1af12d5`, 2026-05-11). This identified which TinyUSB
  commit the library bundles, so the added drivers (§2) could match it.
- Found an upstream bug: `src/arduino/cdc/Adafruit_USBH_CDC.cpp` is guarded by
  `CFG_TUH_MSC` instead of `CFG_TUH_CDC`. It's fixed in this copy.
- The same repo's web pages
  (`.../tree/master/src/arduino/ports`, `.../tree/master/src/portable`)
  confirmed the supported ports (ch32, esp32, nrf, rp2040, samd, stm32 — no
  Teensy) and that the library doesn't bundle the ChipIdea/EHCI drivers the
  RT1062 needs.

---

## 2. TinyUSB (core USB stack)

**Source:** https://github.com/hathach/tinyusb
**Obtained by:** `git clone`; files taken from commit
`dcd2a4bd0f005835d3edc193309ef3484cd9c8b3` (2026-05-10)
**License:** MIT, Copyright (c) 2012-2026 Ha Thach (tinyusb.org). Each copied
file keeps its own license header.

**Copied** (via `git show dcd2a4bd:<path>`, unmodified except where noted):
- `src/portable/chipidea/ci_hs/`: `dcd_ci_hs.c` (device driver),
  `hcd_ci_hs.c` (host driver), `ci_hs_imxrt.h` (patched: include line),
  `ci_hs_type.h`
- `src/portable/ehci/`: `ehci.c` (patched: include line, interrupt
  threshold set to immediate, and a transfer-size check; each is marked
  `TEENSY4 PORT`), `ehci.h`,
  `ehci_api.h`

**Data / confirmed:**
- Checked by file comparison that Adafruit's bundled `device/usbd.c`,
  `host/usbh.c`, `host/hcd.h` and `class/msc/msc_device.c` are identical to
  commit `dcd2a4bd`, confirming the copied drivers match.
- `hw/bsp/imxrt/family.c` (at `dcd2a4bd`, and on the master branch via
  https://raw.githubusercontent.com/hathach/tinyusb/master/hw/bsp/imxrt/family.c):
  - the IRQ mapping `USB_OTG1_IRQHandler → tusb_int_handler(0)` and
    `USB_OTG2_IRQHandler → tusb_int_handler(1)`, used for the port's
    interrupt routing
  - that both USB PHYs are initialized on RT106x
  - the note that USB buffers should be in DTCM (uncached) on the Cortex-M7
- The list of SDK and CMSIS names the drivers need (`USB1_BASE`,
  `USB_OTG1_IRQn`, `NVIC_EnableIRQ`, `USBPHY1->CTRL_SET`,
  `SCB_CleanDCache_by_Addr`, …): found by searching `dcd_ci_hs.c`,
  `hcd_ci_hs.c`, `ci_hs_imxrt.h` and `ehci.c`. This defined what
  `teensy4_nxp_compat.h` must provide.
- `src/portable/chipidea/ci_hs/dcd_ci_hs.c`: its device init clears the
  USBCMD interrupt-threshold field ("Interrupt Threshold Interval = 0"),
  while `ehci.c`'s host init leaves it at the reset value. This, together
  with the measured 3.0 ms per request, identified the host-side slowdown.
- `src/portable/ehci/ehci.h` / `ehci.c`: a qTD has 5 buffer page pointers and
  each transfer uses one qTD (`qtd_init`), which is where the ~16–20 KB
  per-transfer limit comes from.
- `src/class/msc/msc_host.c`: confirmed that the host MSC driver returns to
  idle *before* calling a command's completion callback, so the speed test can
  safely start the next read from inside that callback.
- https://github.com/hathach/tinyusb/tree/master/hw/bsp/imxrt/boards:
  confirmed official `teensy_40` and `teensy_41` board support.
- https://raw.githubusercontent.com/hathach/tinyusb/master/hw/bsp/imxrt/boards/teensy_41/board.mk:
  confirmed the MCU is defined as `CPU_MIMXRT1062DVL6A` and the board is
  flashed with `teensy_loader_cli --mcu=imxrt1062`.
- https://github.com/hathach/tinyusb/tree/master/examples/dual: confirmed
  host+device dual-role examples exist (`dynamic_switch`,
  `host_hid_to_device_cdc`, `host_info_to_device_cdc`).
- https://github.com/hathach/tinyusb/issues/119 (listed in the option-2
  project's `REFERENCES.md`, #5): the maintainer confirms RT10xx device mode is
  fully supported and was tested with the `cdc_msc` example.

---

## 3. Teensyduino core (PJRC)

**Source:** the locally installed PlatformIO package `framework-arduinoteensy`
1.162.0 (Teensyduino 1.62), at
`%USERPROFILE%\.platformio\packages\framework-arduinoteensy\cores\teensy4\`.
Public upstream: https://github.com/PaulStoffregen/cores. The installed copy
is what was actually read, and it may differ slightly from upstream master.
**License:** MIT-style with an extra condition 2, Copyright (c) 2019
PJRC.COM, LLC. The notice is reproduced in
`ports/teensy4/Adafruit_TinyUSB_teensy4.cpp`, as the license requires.

**Adapted into `ports/teensy4/Adafruit_TinyUSB_teensy4.cpp`:**
- `usb.c`, `usb_init()`:
  - the `PMU_REG_3P0` USB PHY regulator setting
  - turning on the USB clock gate (`CCM_CCGR6`)
  - the "bootloader left USB1 running → reset controller and PHY" check and sequence
  - PHY power-up (`USBPHY1_CTRL_CLR = CLKGATE`, `USBPHY1_PWD = 0`)
  - `attachInterruptVector(IRQ_USB1, …)`
- `usb.c`, `_reboot_Teensyduino_()`: reboot to the bootloader with
  `bkpt #251`, and the secure-mode check (`HW_OCOTP_CFG5 & 0x02`).
- `yield.cpp`: the duties of the stock `yield()` (HardwareSerial events,
  `EventResponder::runFromYield()`), kept in the replacement `yield()`.

**Data / confirmed:**
- `startup.c`:
  - `usb_pll_start()` runs whether or not USB is enabled, so PLL3 (USB1) is
    already running when the port starts
  - the fault handler calls `usb_isr()`, which is why the port supplies a
    no-op one
- `usb_serial.h`, `usb_inst.cpp`, `usb_dev.h`: with `USB_DISABLED`, the
  core's `Serial` becomes a stub that does nothing. Also confirmed the cause of
  the "No USB" build failure in `yield.cpp` (undeclared `serialEvent`), which
  led to `include/teensy_usb_disabled_fix.h`. That workaround copies the weak
  C declaration from `usb_serial.h`.
- `imxrt.h`: register and bit names and addresses used throughout the port and
  compat header:
  - `IMXRT_USB1/2_ADDRESS`, `IMXRT_USBPHY1/2_ADDRESS`
  - `IRQ_USB1 = 113`, `IRQ_USB2 = 112`
  - `USBPHY*` register offsets (these define the `teensy4_usbphy_t` layout)
  - `USBPHY_CTRL_*`, `CCM_ANALOG_PLL_USB2*`, `HW_OCOTP_CFG0/1/5`
  - `NVIC_ENABLE_IRQ` / `NVIC_DISABLE_IRQ`, and `arm_dcache_flush` /
    `arm_dcache_delete` / `arm_dcache_flush_delete`
- `core_pins.h`: the declarations of `yield()` and `yield_active_check_flags`.

---

## 4. USBHost_t36 (PJRC)

**Source:** the local copy shipped with Teensyduino 1.62,
`framework-arduinoteensy\libraries\USBHost_t36\ehci.cpp`.
Public upstream: https://github.com/PaulStoffregen/USBHost_t36
**License:** MIT, Copyright 2017 Paul Stoffregen. The notice is reproduced in
`ports/teensy4/Adafruit_TinyUSB_teensy4.cpp`.

**Adapted** from `USBHost::begin()`, the `__IMXRT1062__` branch, into
`TinyUSB_Port_InitHost()`:
- the PLL7 (USB2 480 MHz) bring-up loop
- USB2 PHY power-up (`USBPHY2_CTRL_CLR/SET`, `USBPHY2_PWD = 0`)
- the **Teensy 4.1 host-port VBUS enable**:
  `IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_40 = 5`, pad setting `0x0008`, and
  GPIO8 bit 26 driven high. This is the only source found for which pin
  switches the host port's 5 V; without it the drive gets no power.

USBHost_t36 itself is **not** used by this project (see `platformio.ini`).

---

## 5. UsbMscFat (evaluated, not used)

**Source:** https://github.com/wwatson4506/UsbMscFat (web page)

**Data / confirmed:**
- USB mass storage *host* only; it can't make the Teensy appear as a drive.
- Archived 2024-09-26, marked "OUTDATED", and superseded by USBHost_t36.
- Not used. It was checked to answer whether it solves the MSC device gap
  (it doesn't).

---

## 6. vjmuzik/Adafruit_TinyUSB_TeensyCore (design reference only)

**Source:** https://github.com/vjmuzik/Adafruit_TinyUSB_TeensyCore and
https://github.com/vjmuzik/Adafruit_TinyUSB_Arduino. These were studied in
the earlier option-2 project and are documented in that project's
`REFERENCES.md`, entries #8, #11–#21. They were not re-fetched for this one.

**Used as a design reference:** the overall approach to running TinyUSB on a
Teensy 4:
- turn Teensyduino's USB off with `USB_DISABLED`
- route the USB interrupts to TinyUSB with `attachInterruptVector`
- override `yield()` to run the USB task

**No code was copied** from these repos into this project. This project
replaces the fork's 2020 TinyUSB 0.5.0 with the 2026 versions in §1–§2.

---

## Not from an outside source

The following came from general engineering knowledge and was not checked
against a specific source in this session. Verify it before citing it in the
SRS:
- Throughput estimates (USB 2.0 practical bulk ceiling of about 40–45 MB/s,
  flash drive per-command delay of about 0.2–1 ms, predicted bridge speeds)
- The comparison of other chips and boards with dual USB High-Speed, and their
  prices
- The FAT32 vs. exFAT timestamp and file-size comparison
- The statement that the RT1062's DCP engine supports hardware SHA-256

The test procedure, the speed test and read-only passthrough in
`src/main.cpp`, and the SCSI command recorder (`src/scsi_trace.*`) are
original to this project. The SCSI opcode names in `scsi_trace.cpp` and the
MODE SENSE(10) response layout in `Adafruit_USBD_MSC.cpp` follow the standard
SCSI command set. They were written from general knowledge, not checked
against a specific document in this session.
