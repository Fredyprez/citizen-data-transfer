// DIAGNOSTICS (dev builds only; never in a field release).
// SCSI command recorder for diagnosing hosts we can't attach a log to
// (e.g. an iPhone).
//
// Every SCSI command the USB host sends to the Teensy's drive is recorded
// (opcode, pass/fail, error code), with runs of identical commands merged.
// The record is saved to the Teensy's EEPROM (flash-emulated, survives
// power-off) whenever USB traffic pauses briefly.
//
// At boot, whatever was saved last time is kept in RAM as the "previous
// session" before this session starts recording. So: use the Teensy on the
// phone, then plug it into the PC and type 'l' in the serial monitor to see
// what the phone did. Type 'c' for the current (PC) session.
//
// Only reads and writes the Teensy's own EEPROM; never touches the flash
// drive on the host port.

#pragma once

#include <Arduino.h>

void scsi_trace_begin(void);          // call once at the top of setup()
void scsi_trace_task(void);           // call every loop(); saves when idle
void scsi_trace_print_previous(Print &out);
void scsi_trace_print_current(Print &out);
