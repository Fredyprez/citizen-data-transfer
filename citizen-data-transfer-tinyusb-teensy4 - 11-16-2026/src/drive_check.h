#pragma once
#include <stdint.h>

// Check a newly identified drive's partition table and filesystems, then
// present it to the phone/PC or reject it (s_drive_rejected). Fail-closed:
// the drive is presented only after every check passes.
void drive_check_begin(uint8_t dev_addr);
