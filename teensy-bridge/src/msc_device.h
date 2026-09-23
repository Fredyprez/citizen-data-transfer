#ifndef MSC_DEVICE_H
#define MSC_DEVICE_H

#include <Arduino.h>

// Call once from setup(), after hostDrive has been constructed (see
// host_drive.h) but the device doesn't need the drive to be READY yet --
// tud_msc_test_unit_ready / setUnitReady handles that distinction.
void mscDeviceBegin();

// Call every loop() iteration alongside myusb.Task() (see host_drive.h /
// main.cpp) -- some TinyUSB ports need an explicit polling call, gated by
// TINYUSB_NEED_POLLING_TASK; harmless to call unconditionally since it's
// a no-op where not needed.
void mscDeviceTask();

// Called once hostDrive transitions to ready (i.e. right after a real
// drive is detected and validated on the host side) so the phone-facing
// volume's reported capacity matches the real source drive. This is the
// ONLY place capacity gets set -- there is no synthetic/translated
// capacity anywhere in this design, per the scope decision to drop
// NTFS/catalog support and go pure passthrough.
void mscDeviceNotifyDriveReady();
void mscDeviceNotifyDriveRemoved();

#endif
