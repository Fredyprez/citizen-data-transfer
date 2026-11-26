// The phone/PC side (USB1): the USB device and its mass storage interface.
// What the drive holds, and whether it can be written, comes from disk.h.
#pragma once
#include "Adafruit_TinyUSB.h"

// The drive the phone/PC sees (used by the disk.h implementation)
extern Adafruit_USBD_MSC usb_msc;

// Set up the USB device and its drive. Nothing enumerates until yield()
// first runs tud_task() after setup().
void device_begin(void);
