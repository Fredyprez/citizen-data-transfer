// Presents the RP2350-equivalent read-only MSC volume to the phone, using
// Adafruit's TinyUSB Arduino wrapper (Adafruit_USBD_MSC). This is the
// direct Teensy equivalent of msc_device_bridge.c from the RP2350 version
// of this project -- same SCSI-level logic (read-only enforcement, real
// source geometry reported as-is, no translation), different underlying
// library/callback API.
//
// Read-only enforcement here is SINGLE-LAYER, not the two-layer defense
// the RP2350 version had: I could not confirm an Adafruit_USBD_MSC
// equivalent of tud_msc_is_writable_cb (the "advertise as write-protected
// to the OS" layer) in what I had access to -- only the write callback
// itself, which we refuse unconditionally. Worth checking the actual
// installed library header (Adafruit_USBD_MSC.h) once you have it locally
// for a setWritable()/similar method; if one exists, add it for defense
// in depth, matching the RP2350 version's approach.

#include "msc_device.h"
#include "host_drive.h"
#include <Adafruit_TinyUSB.h>

Adafruit_USBD_MSC usb_msc;

static bool s_drive_ready = false;

// ---- Callbacks, matching Adafruit_USBD_MSC's confirmed real signatures ----

static int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
    if (!s_drive_ready) return -1;
    if (bufsize % 512 != 0) return -1;   // same block-alignment assumption used throughout this project

    uint16_t count = (uint16_t) (bufsize / 512);
    if (!hostDrive.readSectors(lba, count, (uint8_t *) buffer)) {
        return -1;
    }
    return (int32_t) bufsize;
}

// This is the ONLY place a write could happen in this entire firmware,
// and it deliberately never does. Matches the RP2350 version's
// tud_msc_write10_cb -- always refuse, unconditionally, regardless of
// what's requested.
static int32_t msc_write_cb(uint32_t lba, uint8_t *buffer, uint32_t bufsize) {
    (void) lba; (void) buffer; (void) bufsize;
    return -1;
}

static void msc_flush_cb(void) {
    // Nothing to flush -- there is no write-back cache, because there is
    // no write path. Present for API completeness only.
}

void mscDeviceBegin() {
    // 8/16/4 character limits per Adafruit's confirmed setID signature.
    usb_msc.setID("YourCnty", "Evidence Bridge", "1.0");
    usb_msc.setReadWriteCallback(msc_read_cb, msc_write_cb, msc_flush_cb);

    // Start not-ready -- matches the confirmed pattern from Adafruit's own
    // SD-card example, where the volume is only marked ready once a real
    // backing store is actually available. Here that's "a real drive is
    // plugged into the host port and passed validation," not something
    // that's true at boot.
    usb_msc.setUnitReady(false);
    usb_msc.begin();
}

void mscDeviceTask() {
#ifdef TINYUSB_NEED_POLLING_TASK
    TinyUSBDevice.task();
#endif
}

void mscDeviceNotifyDriveReady() {
    s_drive_ready = true;
    usb_msc.setCapacity(hostDrive.sectorCount(), hostDrive.sectorSize());
    usb_msc.setUnitReady(true);

    // Per Adafruit's own example comment: additional class driver state
    // changes after initial enumeration may need a re-enumeration to take
    // effect on the host side.
    if (TinyUSBDevice.mounted()) {
        TinyUSBDevice.detach();
        delay(10);
        TinyUSBDevice.attach();
    }
}

void mscDeviceNotifyDriveRemoved() {
    s_drive_ready = false;
    usb_msc.setUnitReady(false);
}
