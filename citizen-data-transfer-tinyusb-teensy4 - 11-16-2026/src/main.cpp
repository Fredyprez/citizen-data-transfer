// Evidence bridge prototype: READ-ONLY PASSTHROUGH (Teensy 4 TinyUSB port).
//
//   HOST (USB2, 5-pin header -> flash drive): identifies the drive (VID/PID,
//   SCSI inquiry, capacity, partition layout and filesystem type, all logged).
//
//   DEVICE (USB1, micro-USB -> phone/PC): presents that drive, block for
//   block, as a READ-ONLY drive, plus a USB serial port (SerialTinyUSB) for
//   the log. Every read from the phone becomes a read from the flash drive;
//   writes are refused and nothing is ever written to the flash drive.
//   Unplugging the drive disconnects the Teensy from the phone until the
//   next drive is presented, so the phone drops the drive.
//
// This is a stepping stone, not the final security design: the phone still
// parses the flash drive's own filesystem. The final design presents a
// synthesized volume instead.
//
// Serial monitor commands: b = drive read speed test (phone/PC reads may
// fail while it runs), l / c = SCSI command record from the previous / this
// power-up (see scsi_trace.h).
//
// LED: off = no power / no firmware,
//      solid from power-up with no drive attached = stuck in USB startup,
//      slow blink = running, no drive, fast blink = data being read,
//      solid = drive present and idle,
//      double blink = drive rejected (unplug the bridge to reset).
//
// Build with -DBRINGUP_RAMDISK=1 for the old 8 KB RAM test disk instead.

#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "scsi_trace.h"
#include "config.h"
#include "speed_test.h"
#include "device_side.h"
#include "host_side.h"



static constexpr uint8_t kLedPin = 13;
static constexpr uint8_t kHostRhport = 1;
static constexpr uint8_t kDeviceRhport = 0;
// With no drive, connect to the phone/PC anyway after this long
static constexpr uint32_t kAttachDeadlineMs = 3000;



//--------------------------------------------------------------------+
// Arduino entry points
//--------------------------------------------------------------------+
void setup() {
  // LED on before any USB code runs. If it then never starts blinking (with
  // no drive attached), startup is stuck inside USB initialization. If it
  // never lights at all, the board has no power or no firmware.
  pinMode(kLedPin, OUTPUT);
  digitalWrite(kLedPin, HIGH);

  // Load last session's SCSI command record before this one starts
  scsi_trace_begin();

  // Device on USB1. begin() resets the descriptor tables and adds
  // SerialTinyUSB, so strings and extra interfaces must come after it.
  // Nothing enumerates until yield() first runs tud_task() after setup().
  TinyUSBDevice.begin(kDeviceRhport);
  TinyUSBDevice.setManufacturerDescriptor("USF CIS4910 Group 4");
  TinyUSBDevice.setProductDescriptor("Evidence Bridge bring-up");

#if BRINGUP_RAMDISK
  usb_msc.setID("USF-G4", "Bridge Bring-up", "0.1");
  usb_msc.setCapacity(DISK_BLOCK_NUM, DISK_BLOCK_SIZE);
  usb_msc.setUnitReady(true);
#else
  usb_msc.setID("USF-G4", "Evidence Bridge", "0.2");
  usb_msc.setCapacity(1, 512); // placeholder until a drive is identified
  usb_msc.setUnitReady(false); // "no medium" until then
#endif
  usb_msc.setReadWriteCallback(msc_read_cb, msc_write_cb, msc_flush_cb);
  usb_msc.setWritableCallback(msc_writable_cb);
  usb_msc.begin();

#if !BRINGUP_RAMDISK
  // Don't appear to the phone/PC until a drive is presented or 3 s have
  // passed (device_connection_task())
  TinyUSBDevice.detach();
#endif

  // Host on USB2 (turns on the Teensy 4.1 host-port 5V)
  USBHost.begin(kHostRhport);
}

// Connected to the phone/PC once a drive is presented. With no drive since
// power-up, it also connects after 3 s ("no medium"), for the serial log.
// Removing the drive disconnects the bridge until the next drive passes
// the checks, so the phone drops it like a removed USB stick: an iPhone
// ignored a 50 ms and a 1 s disconnect and kept the removed drive in Files
// (2026-11-12 and 11-15 traces).
static void device_connection_task(void) {
#if !BRINGUP_RAMDISK
  static bool attached = false;
  static bool presented = false;
  static bool withdrawn = false; // a drive was removed since power-up

  // Not a plain USB drive, or a malformed filesystem: cut the drive's power
  // and stay disconnected from the phone until the bridge is unplugged
  if (s_drive_rejected) {
    TinyUSB_Port_SetHostVbus(false);
    TinyUSBDevice.detach();
    return;
  }
  if (s_pt_ready != presented) {
    presented = s_pt_ready;
    if (!presented) { // drive removed: stay disconnected
      withdrawn = true;
      TinyUSBDevice.detach();
      attached = false;
    } else if (attached) { // was showing "no medium": reconnect
      TinyUSBDevice.detach();
      delay(1000);
      TinyUSBDevice.attach();
    } else {
      TinyUSBDevice.attach();
      attached = true;
    }
  } else if (!attached && !withdrawn && millis() > kAttachDeadlineMs) {
    TinyUSBDevice.attach(); // no drive since power-up: for the serial log
    attached = true;
  }
#endif
}

void loop() {
  static uint32_t last_blink = 0;
  static uint32_t last_status = 0;
  static bool led = false;
  uint32_t const now = millis();

  device_connection_task();

  if (s_drive_rejected) { // double blink every second = drive rejected
    uint32_t const t = now % 1000;
    digitalWrite(kLedPin, t < 100 || (t >= 200 && t < 300));
  } else if (s_bench.active || (now - s_last_io_ms < 150 && s_last_io_ms != 0)) {
    if (now - last_blink >= 80) { // fast blink = transfer in progress
      last_blink = now;
      led = !led;
      digitalWrite(kLedPin, led);
    }
  } else if (s_drive_addr) {
    digitalWrite(kLedPin, HIGH);
  } else if (now - last_blink >= 500) {
    last_blink = now;
    led = !led;
    digitalWrite(kLedPin, led);
  }

  if (now - last_status >= 5000) {
    last_status = now;
    SerialTinyUSB.printf("[status] device %s (%s speed), drive %s%s\r\n",
                         TinyUSBDevice.mounted() ? "mounted" : "not mounted",
                         tud_speed_get() == TUSB_SPEED_HIGH ? "high" : "full",
                         s_drive_addr ? "present" : "none",
#if BRINGUP_RAMDISK
                         ", serving RAM test disk"
#else
                         s_pt_ready ? ", serving it READ-ONLY" : ""
#endif
    );
  }
  scsi_trace_task();

  // Serial monitor commands:
  //   b = re-run the speed test
  //   l = SCSI commands from the PREVIOUS power-up (e.g. the phone)
  //   c = SCSI commands from this power-up
  while (SerialTinyUSB.available()) {
    switch (SerialTinyUSB.read()) {
    case 'b':
      s_bench_pending = true;
      break;
    case 'l':
      scsi_trace_print_previous(SerialTinyUSB);
      break;
    case 'c':
      scsi_trace_print_current(SerialTinyUSB);
      break;
    default:
      break;
    }
  }

  // Start the speed test only once someone is listening (DTR set)
  if (s_bench_pending && !s_bench.active && SerialTinyUSB) {
    s_bench_pending = false;
    if (s_drive_addr) {
      bench_begin(s_drive_addr);
    } else {
      SerialTinyUSB.println("[bench] no drive attached");
    }
  }

  // No TinyUSBDevice.task()/USBHost.task() here: the Teensy 4 port runs
  // both from yield(), which Teensy calls after every loop().
}
