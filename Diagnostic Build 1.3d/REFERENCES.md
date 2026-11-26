# References

Every outside source this project took code or data from, and what was taken
from each. Sources were consulted on 2026-09-30, except where an entry gives
another date.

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
  `lib/Adafruit_TinyUSB_Arduino/`. Twelve of these files carry small
  patches marked `TEENSY4 PORT` (plus two of the TinyUSB files in §2,
  fourteen in total); the list is in `docs/TINYUSB-PORT.md`, or run
  `grep -rl "TEENSY4 PORT" lib/`.
- `examples/MassStorage/msc_ramdisk/ramdisk.h` → `src/ramdisk.cpp` (was
  `src/ramdisk.h` until 2026-11-25): the 8 KB FAT12 test disk image
  containing `README.TXT`.

**Adapted:**
- `examples/MassStorage/msc_ramdisk/msc_ramdisk.ino`: the read, write and
  ready callbacks and the `Adafruit_USBD_MSC` setup calls (now
  `src/device_side.cpp` and `src/ramdisk.cpp`; in `src/main.cpp` until
  2026-11-25) follow this example.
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
- `src/class/msc/msc_device.c` and `msc_device.h` (read 2026-11-02, for the
  read-ahead, now in `src/passthrough.cpp`):
  - a read callback may return `TUD_MSC_RET_ASYNC` and finish later with
    `tud_msc_async_io_done()`
  - `TUD_MSC_RET_BUSY` makes TinyUSB call the read callback again later
  - TinyUSB does not check the phone's LBA against the reported capacity,
    which is why `msc_read_cb()` checks it
  - any failed read is reported to the host as "medium not present"
- `src/class/msc/msc_host.c` (read 2026-11-02): the drive's status reply
  (CSW) is passed to the completion callback without checking its signature,
  data residue or the number of bytes received.
- Read 2026-11-09, for the drive checks in `src/host_side.cpp` and
  `src/main.cpp`:
  - `src/host/usbh.c`: `tuh_enum_descriptor_configuration_cb()` is called
    with the full configuration descriptor before SET_CONFIGURATION.
    Returning `false` skips that configuration, and enumeration stops when
    none is left.
  - `src/class/msc/msc_host.c`: `msch_open()` only takes mass storage
    interfaces with the SCSI subclass and Bulk-Only protocol.
  - `src/device/usbd.c` and `dcd_ci_hs.c`: `tud_disconnect()` only clears
    the controller's run bit, so calling it repeatedly is harmless.
  - `src/common/tusb_common.h`: `tu_unaligned_read16()` /
    `tu_unaligned_read32()`, used to read boot sector fields.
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
  - (read 2026-11-12, for `bringup/blink/blink.cpp`) `IOMUXC_GPR_GPR26`–`29`
    are set to `0xFFFFFFFF`, which moves GPIO1–4 onto the fast GPIO6–9. So
    a GPIO2 pin is driven through GPIO7.
- `imxrt.h` (read 2026-11-12): `IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_08` / `_09`,
  `GPIO7_GDIR`, `GPIO7_DR_SET` and `GPIO7_DR_TOGGLE`, used by the blink
  test.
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

## 7. Axon upload behavior (for the parity test)

Consulted 2026-11-03. **Data / confirmed** only; no code taken. These describe
what a normal browser upload to Axon keeps, which is the baseline the bridge
is compared against.

- Valenzuela, J. R. Jr., *Validation Testing of the Multimedia Created and
  Transmitted by the Axon Capture Mobile Application for Apple iOS*, M.S.
  thesis, University of Colorado Denver, 2022.
  https://artsandmedia.ucdenver.edu/docs/librariesprovider27/ncmf-docs/theses/valenzuela_thesis_fall2022.pdf
  - Tested on an iPhone 12 with iOS 15.6.1 and Axon Capture 5.7.0, using an
    Axon Citizen link opened in Safari.
  - The "Browse" option (choosing files from Apple Files) delivered all test
    files unaltered (Table 7 and Conclusions). The files were stored "On My
    iPhone", not on a USB drive.
  - The "Photo Library" option converted HEIC to JPEG, and its resize options
    removed most EXIF metadata, including GPS.
- Axon Enterprise, *Axon Citizen Guide*, Document Revision E, April 2022.
  https://my.axon.com/sfc/servlet.shepherd/document/download/069f3000006KoBBAA0
  - p. 26: when a device doesn't send a created date, "the Recorded On date
    is set to the time the file is received in Axon Evidence".
  - A private link allows one submission of up to 16 files, 60 GB per file
    and 200 GB in total, and expires after 3 days.
- Axon Evidence product guide, Evidence details page.
  https://www.axon.com/help/axon-evidence/software/axon-evidence/evidence/manage-evidence/evidence-details-page.htm
  - File data shows "Original date/time" and "Document Checksum". The page
    does not say how they are filled in.
- MDN Web Docs, `File`. https://developer.mozilla.org/en-US/docs/Web/API/File
  - A browser exposes only the file's name, size, type and `lastModified`.
    It has no created or last-access date, so a web upload can't send them.
- WebKit Bug 207088. https://bugs.webkit.org/show_bug.cgi?id=207088
  - User reports that iOS's photo picker removed EXIF data and original file
    names (iOS 14–17). It doesn't mention the Files app.

---

## 8. Drive formats (for the drive checks)

Consulted 2026-11-09 (GPT entry 2026-11-12). **Data / confirmed** only; no
code taken. The byte offsets the drive checks read (named constants in
`src/fs_parse.cpp` since 2026-11-25; before that in `src/drive_check.cpp`,
and in `src/host_side.cpp` until 2026-11-12) were checked against these:

- Microsoft, *exFAT file system specification*, §3.1 Main Boot Sector.
  https://learn.microsoft.com/en-us/windows/win32/fileio/exfat-specification
  - FileSystemName at 3, VolumeLength at 72 (8 bytes, in sectors),
    BytesPerSectorShift at 108. BytesPerSectorShift is 9 (512 bytes) to 12
    (4096 bytes).
- Wikipedia, *BIOS parameter block*.
  https://en.wikipedia.org/wiki/BIOS_parameter_block
  - Bytes per sector at 0x0B, 16-bit total sectors at 0x13, 32-bit total
    sectors at 0x20, file system type label at 0x36 (FAT12/16) and 0x52
    (FAT32). Secondary source; Microsoft's FAT specification v1.03 itself
    was not read.
- Wikipedia, *Master boot record*.
  https://en.wikipedia.org/wiki/Master_boot_record
  - Partition table at 446, four 16-byte entries. Each entry has the type at
    +4, the first LBA at +8 and the sector count at +12. Boot signature
    `55 AA` at 510.
- Wikipedia, *GUID Partition Table*, §Protective MBR (LBA 0).
  https://en.wikipedia.org/wiki/GUID_Partition_Table
  - A GPT disk keeps a protective MBR at LBA 0 holding "a single partition
    of type EEh, encompassing the entire GPT drive". The checks reject a
    drive with a type 0xEE entry as GPT.
- NXP, *AN12238 i.MX RT Flashloader Use Case*, Rev. 3, §4.3 (read
  2026-11-12, for the custom board's boot fuse in `docs/BRINGUP.md`).
  https://www.nxp.com/docs/en/nxp/application-notes/AN12238.pdf
  - `efuse-program-once <addr> <data>`: `<addr>` is the OTP word index, and
    `<data>` is hex without `0x`. Bits only go from 0 to 1.
  - Boot fuse example (RT1050): `efuse-program-once 0x06 00000010`, with
    shadow register `0x401F4460`; index `0x05` is the other BOOT_CFG word.
  - Embedded Artists' fuse guide uses index `0x06` value `0x2` to close the
    chip (`SEC_CONFIG`), so `SEC_CONFIG` shares that word.
    https://www.embeddedartists.com/wp-content/uploads/2020/03/iMX_Howto_Program_Fuses.pdf
- NXP MCUXpresso Secure Provisioning Tool 26.09, installed at
  `C:\nxp\SEC_Provi_26.09` (read 2026-11-12):
  - SPSDK fuse map `tools\spsdk\_internal\spsdk\data\devices\mimxrt1064\fuses.json`
    (the RT1060 entry is an alias of it): index `0x06` / offset `0x460` holds
    `SEC_CONFIG[1]` at bit 1 ("Closed: the program image executes only if
    authenticated") and `BT_FUSE_SEL` at bit 4. Index `0x05` / offset `0x450`
    bits 4–7 select the boot device, where 0 = "FlexSPI (Serial NOR)".
  - `data\targets\MIMXRT1060\MIMXRT1060.json`: the FlexSPI NOR clock codes
    used in the option word, where 1 = 30 MHz, 2 = 50, 3 = 60, 4 = 75,
    5 = 80, 6 = 100, 7 = 120, 8 = 133 and 9 = 166 MHz. The ROM USB loader is
    VID/PID `1FC9:0135`.
  - *Secure Provisioning Tool User Guide* 26.09, §5.6 Flash Programmer: it
    loads `.hex`/`.srec` files at their own addresses.
- USB-IF, *Defined Class Codes*. https://www.usb.org/defined-class-codes
  - Mass Storage is base class 08h and HID is 03h. Both are used only in
    interface descriptors, which is why the check looks at every interface.

---

## 9. Drive timeout (for the 20 s value)

Consulted 2026-11-25. **Data / confirmed** only; no code taken. Used to set
`kDriveTimeoutMs` in `src/passthrough.cpp`: longer than a healthy
drive's slowest answer, shorter than the phone's own command timeout.

Phone/PC command timeouts:
- Linux `drivers/scsi/sd.h`: `SD_TIMEOUT` is `30 * HZ` (30 s), with up to 5
  retries. usb-storage includes this header. Android uses the same driver.
  https://gitea.osmocom.org/dect/linux-2.6/src/commit/e293e599524f74532b0add53ddf80f10ff854598/drivers/scsi/sd.h
  - Red Hat, *Controlling the SCSI Command Timer*: default 30 s.
    https://docs.redhat.com/en/documentation/red_hat_enterprise_linux/5/html/online_storage_reconfiguration_guide/task_controlling-scsi-command-timer-onlining-devices
  - Alan Stern (linux-scsi): USB imposes no timeout of its own; the value is
    whatever the device needs.
- macOS mass storage driver: "Read Time Out Duration" 30000 (ms, so 30 s) in
  registry dumps on forum and mailing-list posts. Not official documentation.
  https://developer.apple.com/forums/thread/802099 ,
  https://lists.apple.com/archives/darwin-dev/2008/Jun/msg00129.html
- Windows disk class `TimeOutValue`: sources disagree, 10 s or 60 s.
  https://learn.microsoft.com/en-us/windows-hardware/drivers/storage/registry-entries-for-scsi-miniport-drivers ,
  https://docs.aws.amazon.com/ebs/latest/userguide/timeout-nvme-ebs-volumes.html
- iOS: no source found.

Slowest answer from a healthy drive:
- Flash: garbage-collection pauses are milliseconds (FAST '17,
  https://ucare.cs.uchicago.edu/pdf/fast17-tinyTailFlash.pdf). The bridge
  never writes, so write-flush stalls don't apply.
- Hard drives, standby to ready: about 3.5–4 s on one Seagate model, 8.5–17 s
  on others (Seagate datasheets), up to 30 s in one Berkeley presentation.
  Some USB bridge chips don't answer at all until the disk has spun up
  (https://www.smartmontools.org/ticket/1519).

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

The test procedure, the speed test, read-only passthrough and read-ahead
(`src/passthrough.cpp`), the drive checks (`src/host_side.cpp`,
`src/drive_check.cpp`, `src/fs_parse.cpp`), the unit tests (`test/`), and
the SCSI command recorder (`src/scsi_trace.*`) are
original to this project. The SCSI opcode names in `scsi_trace.cpp` and the
MODE SENSE(10) response layout in `Adafruit_USBD_MSC.cpp` follow the standard
SCSI command set. They were written from general knowledge, not checked
against a specific document in this session.
