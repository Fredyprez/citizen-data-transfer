// DIAGNOSTICS (dev builds only; never in a field release).
// Drive read speed test: the `b` serial command. Reads the
// same amount of data at several request sizes, to show what the
// per-request overhead costs. Read-only: nothing is written.
#pragma once
#include <stdint.h>

void speed_test_request(void); // run once the serial monitor is open
void speed_test_task(void);    // every loop(): starts a requested test
bool speed_test_running(void);
void speed_test_drive_removed(uint8_t dev_addr); // abort if it was testing it
