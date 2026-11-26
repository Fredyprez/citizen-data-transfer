#include "connection.h"
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"
#include "board.h"
#include "config.h"
#include "disk.h"
#include "host_side.h"

namespace {

// With no drive since power-up, connect anyway after this long (config.h)
constexpr uint32_t kAttachDeadlineMs = BRIDGE_ATTACH_WITHOUT_DRIVE_MS;
constexpr bool kAttachWithoutDrive = kAttachDeadlineMs != 0;

// A drive presented while showing "no medium" is announced by disconnecting
// this long, then reconnecting
constexpr uint32_t kReconnectGapMs = 1000;

} // namespace

void connection_begin(void) { TinyUSBDevice.detach(); }

void connection_task(void) {
  static bool attached = false;
  static bool presented = false;
  static bool withdrawn = false; // a drive was removed since power-up

  if (drive_rejected()) {
    host_power(false);
    TinyUSBDevice.detach();
    return;
  }
  if (disk_presented() != presented) {
    presented = disk_presented();
    if (!presented) { // drive removed: stay disconnected
      withdrawn = true;
      TinyUSBDevice.detach();
      attached = false;
    } else if (attached) { // was showing "no medium": reconnect
      TinyUSBDevice.detach();
      delay(kReconnectGapMs); // delay() keeps both USB stacks running
      TinyUSBDevice.attach();
    } else {
      TinyUSBDevice.attach();
      attached = true;
    }
  } else if (kAttachWithoutDrive && !attached && !withdrawn &&
             millis() > kAttachDeadlineMs) {
    TinyUSBDevice.attach(); // no drive since power-up: for the serial log
    attached = true;
  }
}
