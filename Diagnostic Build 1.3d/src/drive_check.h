// The drive checks, run after the drive is identified and before the
// phone/PC sees it. Fail-closed: the drive is presented (disk_present())
// only after every check passes; anything else rejects it (drive_reject()).
#pragma once
#include <stdint.h>

void drive_check_begin(uint8_t dev_addr);
