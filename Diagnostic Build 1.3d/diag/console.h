// DIAGNOSTICS (dev builds only; never in a field release).
// The serial monitor console:
//   - a status line every 5 s;
//   - commands: b = drive read speed test (phone/PC reads may fail while it
//     runs), l / c = SCSI command record from the previous / this power-up
//     (scsi_trace.h).
#pragma once

void console_begin(void); // first in setup(): loads the last SCSI record
void console_task(void);  // every loop()
