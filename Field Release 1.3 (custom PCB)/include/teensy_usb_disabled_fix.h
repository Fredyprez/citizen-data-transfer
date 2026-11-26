// Force-included into every file (see build_flags in platformio.ini).
//
// Teensyduino 1.62's cores/teensy4/yield.cpp calls serialEvent(), but that
// function is only declared (in usb_serial.h / usb_seremu.h) when a USB
// serial type is selected. With USB_DISABLED ("No USB") the core itself
// fails to compile:
//   yield.cpp:51: error: 'serialEvent' was not declared in this scope
//
// This supplies the same weak, C-linkage declaration usb_serial.h would
// have. The core's weak yield() that contains the call is replaced by the
// TinyUSB Teensy 4 port's yield() at link time, so the call never runs.

#pragma once

#if defined(__cplusplus) && defined(USB_DISABLED)
extern "C" void serialEvent(void) __attribute__((weak));
#endif
