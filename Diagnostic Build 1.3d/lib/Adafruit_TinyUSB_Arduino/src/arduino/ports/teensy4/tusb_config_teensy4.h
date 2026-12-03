/*
 * The MIT License (MIT)
 *
 * Teensy 4.x (i.MX RT1062) port for Adafruit TinyUSB Arduino.
 *
 * Requires Teensyduino's own USB stack to be off: build with -DUSB_DISABLED
 * (Arduino IDE: Tools -> USB Type -> "No USB").
 *
 * Port roles on Teensy 4.1:
 *   rhport 0 = USB1 = micro-USB connector  -> DEVICE (e.g. to the phone)
 *   rhport 1 = USB2 = 5-pin host header    -> HOST   (e.g. the flash drive)
 */

#ifndef TUSB_CONFIG_TEENSY4_H_
#define TUSB_CONFIG_TEENSY4_H_

#if !defined(USB_DISABLED)
#error "TinyUSB on Teensy 4 needs Teensyduino's USB stack off: add -DUSB_DISABLED to build_flags (Arduino IDE: Tools > USB Type > No USB)"
#endif

//--------------------------------------------------------------------
// COMMON CONFIGURATION
//--------------------------------------------------------------------
#define CFG_TUSB_MCU OPT_MCU_MIMXRT1XXX
#define CFG_TUSB_OS OPT_OS_NONE

#ifndef CFG_TUSB_DEBUG
#define CFG_TUSB_DEBUG 0
#endif

// USB DMA buffers. Default placement (no section attribute) puts globals in
// DTCM, which is uncached and DMA-reachable on the RT1062. 32-byte alignment
// matches the Cortex-M7 cache line in case a buffer lands in cached RAM2.
#define CFG_TUSB_MEM_SECTION
#define CFG_TUSB_MEM_ALIGN __attribute__((aligned(32)))

//--------------------------------------------------------------------
// DEVICE CONFIGURATION (rhport 0 / USB1)
//--------------------------------------------------------------------
#define CFG_TUD_ENABLED 1
#define CFG_TUD_MAX_SPEED OPT_MODE_HIGH_SPEED
#define CFG_TUD_ENDPOINT0_SIZE 64

#ifndef CFG_TUD_CDC
#define CFG_TUD_CDC 1
#endif
#ifndef CFG_TUD_MSC
#define CFG_TUD_MSC 1
#endif
#ifndef CFG_TUD_HID
#define CFG_TUD_HID 0
#endif
#ifndef CFG_TUD_MIDI
#define CFG_TUD_MIDI 0
#endif
#ifndef CFG_TUD_VENDOR
#define CFG_TUD_VENDOR 0
#endif

#define CFG_TUD_CDC_RX_BUFSIZE 512
#define CFG_TUD_CDC_TX_BUFSIZE 512
#define CFG_TUD_CDC_EP_BUFSIZE 512

// Bigger MSC buffer = fewer callbacks per SCSI READ10 = better throughput
#ifndef CFG_TUD_MSC_EP_BUFSIZE
#define CFG_TUD_MSC_EP_BUFSIZE 4096
#endif

#define CFG_TUD_HID_EP_BUFSIZE 64
#define CFG_TUD_MIDI_RX_BUFSIZE 512
#define CFG_TUD_MIDI_TX_BUFSIZE 512
#define CFG_TUD_VENDOR_RX_BUFSIZE 512
#define CFG_TUD_VENDOR_TX_BUFSIZE 512

//--------------------------------------------------------------------
// HOST CONFIGURATION (rhport 1 / USB2)
//--------------------------------------------------------------------
#ifndef CFG_TUH_ENABLED
#define CFG_TUH_ENABLED 1
#endif
#define CFG_TUH_MAX_SPEED OPT_MODE_HIGH_SPEED

// Largest configuration descriptor TinyUSB will set up. Plain drives are
// about 32-85 bytes; a larger (composite) device is never set up, so it
// never reaches the phone, but it isn't formally rejected either: its power
// stays on. Accepted limitation (README, 2026-12-02).
#define CFG_TUH_ENUMERATION_BUFSIZE 256

// Hub support off by default: one device on the host port only. Fewer
// enumerated devices = less attack surface when the attached device is
// untrusted. Override with -DCFG_TUH_HUB=1 if you need hubs.
#ifndef CFG_TUH_HUB
#define CFG_TUH_HUB 0
#endif
#define CFG_TUH_DEVICE_MAX (CFG_TUH_HUB ? 4 : 1)

#ifndef CFG_TUH_MSC
#define CFG_TUH_MSC 1
#endif
#ifndef CFG_TUH_CDC
#define CFG_TUH_CDC 0
#endif
#ifndef CFG_TUH_HID
#define CFG_TUH_HID 0
#endif
#ifndef CFG_TUH_VENDOR
#define CFG_TUH_VENDOR 0
#endif

#define CFG_TUH_MSC_MAXLUN 4

#endif
