#pragma once
#include "Adafruit_TinyUSB.h"

extern volatile uint8_t s_drive_addr;
extern volatile bool s_drive_rejected;
extern Adafruit_USBH_Host USBHost;