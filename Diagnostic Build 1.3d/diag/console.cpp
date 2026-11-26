#include "console.h"
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "disk.h"
#include "host_side.h"
#include "log.h"
#include "scsi_trace.h"
#include "speed_test.h"

namespace {

constexpr uint32_t kStatusIntervalMs = 5000;

void print_status(void) {
  LOG("[status] device %s (%s speed), drive %s%s\r\n",
      TinyUSBDevice.mounted() ? "mounted" : "not mounted",
      tud_speed_get() == TUSB_SPEED_HIGH ? "high" : "full",
      drive_addr() ? "present" : "none",
#if BRINGUP_RAMDISK
      ", serving RAM test disk"
#else
      disk_presented() ? ", serving it READ-ONLY" : ""
#endif
  );
}

void handle_commands(void) {
  while (SerialTinyUSB.available()) {
    switch (SerialTinyUSB.read()) {
    case 'b': // re-run the speed test
      speed_test_request();
      break;
    case 'l': // SCSI commands from the PREVIOUS power-up (e.g. the phone)
      scsi_trace_print_previous(SerialTinyUSB);
      break;
    case 'c': // SCSI commands from this power-up
      scsi_trace_print_current(SerialTinyUSB);
      break;
    default:
      break;
    }
  }
}

} // namespace

void console_begin(void) {
  // Load last session's SCSI command record before this one starts
  scsi_trace_begin();
}

void console_task(void) {
  static uint32_t last_status = 0;
  uint32_t const now = millis();
  if (now - last_status >= kStatusIntervalMs) {
    last_status = now;
    print_status();
  }
  scsi_trace_task();
  handle_commands();
  speed_test_task();
}
