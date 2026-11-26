// DIAGNOSTICS (dev builds only; never in a field release).
// Plugs the development tools into the firmware's add-on hooks
// (src/addons.h): the serial console with its commands, the speed test and
// the SCSI record.
#include "addons.h"
#include "console.h"
#include "speed_test.h"

void addon_begin(void) { console_begin(); }

void addon_task(void) { console_task(); }

bool addon_drive_busy(void) { return speed_test_running(); }

void addon_drive_removed(uint8_t dev_addr) {
  speed_test_drive_removed(dev_addr);
}
