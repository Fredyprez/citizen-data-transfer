// Evidence Bridge firmware: a READ-ONLY USB passthrough. A citizen's flash
// drive plugs into the host port (USB2); the deputy's phone plugs into the
// device port (USB1) and sees the drive's files read-only. The phone only
// ever talks to the bridge, never to the drive.
//
// Modules (README, code section):
//   host_side     the flash drive (USB2): accepts mass storage only,
//                 identifies the drive, owns its state and rejection
//   drive_check   the checks before the phone sees the drive
//     fs_parse    MBR and boot sector parsing (also unit-tested on a PC)
//   disk.h        what the phone sees: passthrough.cpp (the drive, read
//                 ahead, write refusal)
//   device_side   the phone/PC side (USB1)
//   connection    when the phone/PC is connected; the rejection action
//   status_led    the LED pattern
//   board         Teensy 4.1 or custom PCB pins
//   addons        hooks for optional add-ons; none in field builds
#include <Arduino.h>
#include "addons.h"
#include "board.h"
#include "connection.h"
#include "device_side.h"
#include "disk.h"
#include "host_side.h"
#include "status_led.h"

void setup() {
  // LED on before any USB code runs. If it then never starts blinking (with
  // no drive attached), startup is stuck inside USB initialization. If it
  // never lights at all, the board has no power or no firmware.
  led_begin();
  led_write(true);

  addon_begin();
  device_begin();     // USB1: the phone/PC
  connection_begin(); // hidden from the phone/PC until a drive is presented
  host_begin();       // USB2: the flash drive (turns on its 5 V)
}

void loop() {
  drive_timeout_task();
  connection_task();
  status_led_task();
  addon_task();

  // No TinyUSBDevice.task()/USBHost.task() here: the Teensy 4 port runs
  // both from yield(), which Teensy calls after every loop().
}
