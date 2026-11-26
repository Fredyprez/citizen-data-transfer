// Hooks for optional add-ons: code that only some builds link in. Builds
// without add-ons get the do-nothing defaults in addons.cpp.
#pragma once
#include <stdint.h>

void addon_begin(void); // first in setup(), before USB starts
void addon_task(void);  // every loop()

// An add-on is reading the drive itself: the passthrough starts no
// read-ahead, and the LED shows reading
bool addon_drive_busy(void);

void addon_drive_removed(uint8_t dev_addr);
