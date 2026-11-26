// Settings and the names the bridge reports to the phone/PC. The defaults
// here are the field release; a build environment in platformio.ini can
// override any of them with -D.
#pragma once
#include <stdint.h>

// The only block size the bridge supports: the drive's blocks, the blocks
// presented to the phone/PC, and the sectors of an accepted volume.
constexpr uint32_t kBlockSize = 512;

// Reported to the phone/PC: the USB descriptor strings, and the drive's SCSI
// INQUIRY (vendor at most 8 characters, product 16, version 4).
#ifndef BRIDGE_USB_MANUFACTURER
#define BRIDGE_USB_MANUFACTURER "USF CIS4910 Group 4"
#endif
#ifndef BRIDGE_USB_PRODUCT
#define BRIDGE_USB_PRODUCT "Evidence Bridge"
#endif
#ifndef BRIDGE_SCSI_VENDOR
#define BRIDGE_SCSI_VENDOR "USF-G4"
#endif
#ifndef BRIDGE_SCSI_PRODUCT
#define BRIDGE_SCSI_PRODUCT "Evidence Bridge"
#endif
#ifndef BRIDGE_VERSION
#define BRIDGE_VERSION "1.3"
#endif

// Log lines over a USB serial port (log.h). Off: no serial port.
#ifndef BRIDGE_LOG
#define BRIDGE_LOG 0
#endif

// With no drive since power-up, connect to the phone/PC anyway after this
// many ms ("no medium"). 0: connect only while a drive is presented.
#ifndef BRIDGE_ATTACH_WITHOUT_DRIVE_MS
#define BRIDGE_ATTACH_WITHOUT_DRIVE_MS 0
#endif
