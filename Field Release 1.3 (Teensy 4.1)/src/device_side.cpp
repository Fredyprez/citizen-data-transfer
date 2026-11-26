#include "device_side.h"
#include "board.h"
#include "config.h"
#include "disk.h"

Adafruit_USBD_MSC usb_msc;

static void msc_flush_cb(void) {}

void device_begin(void) {
  // begin() resets the descriptor tables and adds the USB serial port (if
  // the build has one), so strings and extra interfaces must come after it
  TinyUSBDevice.begin(kDeviceRhport);
  TinyUSBDevice.setManufacturerDescriptor(BRIDGE_USB_MANUFACTURER);
  TinyUSBDevice.setProductDescriptor(BRIDGE_USB_PRODUCT);

  usb_msc.setID(BRIDGE_SCSI_VENDOR, BRIDGE_SCSI_PRODUCT, BRIDGE_VERSION);
  disk_begin();
  usb_msc.setReadWriteCallback(disk_read_cb, disk_write_cb, msc_flush_cb);
  usb_msc.setWritableCallback(disk_writable_cb);
  usb_msc.begin();
}
