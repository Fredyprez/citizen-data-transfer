// The flash drive side (USB2): accepts plain mass storage only, identifies
// the drive, starts the drive checks, and keeps the drive's state.
#pragma once
#include <stdint.h>

// Start the USB host (also turns on the drive's 5 V)
void host_begin(void);

uint8_t drive_addr(void);      // the mounted drive's address, 0 = none
uint32_t drive_mount_ms(void); // when it was mounted (millis())

// Reject the drive: logs the reason. connection.cpp then cuts the drive's
// power and disconnects from the phone/PC until the bridge is unplugged;
// the LED double-blinks.
void drive_reject(const char *why);
bool drive_rejected(void);
