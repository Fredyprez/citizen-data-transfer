#ifndef HOST_DRIVE_H
#define HOST_DRIVE_H

#include <Arduino.h>
#include <USBHost_t36.h>

// Thin synchronous wrapper around USBHost_t36's USBDrive class. Exists for
// two reasons:
//   1. msReadSectorsWithCB() is callback-based (async); the rest of this
//      project's logic (and, eventually, the phone-facing device side)
//      wants a simple blocking "read N sectors, get true/false" call --
//      same reasoning as do_host_read() in the RP2350 version of this
//      project.
//   2. This file is the ONLY place that talks to the drive. It deliberately
//      never calls msWriteBlocks() anywhere -- that function exists on the
//      underlying USBDrive class, but nothing in this project's call graph
//      reaches it. If you're extending this file, do not add a write path
//      here without treating that as a deliberate, separately-reviewed
//      decision, not an incidental addition.
//
// NOTE: geometry/capacity query method name is NOT confirmed against the
// actual USBHost_t36.h I have access to -- I found msReadSectorsWithCB and
// msWriteBlocks directly in the real header, but not a capacity/sector
// count accessor. Check the actual installed library header
// (Arduino/libraries/USBHost_t36/USBHost_t36.h once PlatformIO pulls it in)
// for the real method name and fix hostDriveInit()'s TODO before relying
// on this.

class HostDrive {
public:
    // Call once from setup(), after USBHost myusb / USBDrive myDrive have
    // been constructed at file scope (see host_drive.cpp for the pattern).
    void begin(USBDrive *drive);

    // True once a drive is plugged in AND has passed geometry validation
    // (same philosophy as the RP2350 version -- reject implausible
    // block size/count rather than trusting them blindly).
    bool ready();

    uint32_t sectorCount();
    uint16_t sectorSize();

    // Temporary manual setters, needed because the real USBDrive capacity
    // query method isn't confirmed yet (see main.cpp's TODO). Once that's
    // resolved, geometry should be read directly from the drive here
    // instead of being set externally -- these setters are a stopgap, not
    // the intended final design.
    void readySet(bool r) { ready_ = r; }
    void setGeometry(uint32_t sectors, uint16_t sectorBytes) {
        sectorCount_ = sectors;
        sectorSize_ = sectorBytes;
    }

    // Blocking read of `count` sectors starting at `lba` into `buf`.
    // Returns false on timeout or a reported error -- caller should treat
    // that as an I/O failure, not retry indefinitely.
    bool readSectors(uint32_t lba, uint16_t count, uint8_t *buf);

private:
    USBDrive *drive_ = nullptr;
    bool ready_ = false;
    uint32_t sectorCount_ = 0;
    uint16_t sectorSize_ = 512;   // matches every other assumption in this project until proven otherwise

    static constexpr uint32_t kIoTimeoutMs = 5000;   // same 5s budget used throughout the RP2350 version
};

extern HostDrive hostDrive;

#endif
