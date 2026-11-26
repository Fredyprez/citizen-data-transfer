// Do-nothing defaults for the add-on hooks (addons.h). Weak: an add-on that
// is linked in replaces them.
#include "addons.h"

__attribute__((weak)) void addon_begin(void) {}
__attribute__((weak)) void addon_task(void) {}
__attribute__((weak)) bool addon_drive_busy(void) { return false; }
__attribute__((weak)) void addon_drive_removed(uint8_t) {}
