// Log lines, in printf format:
//   LOG("[host] device %u attached\r\n", dev_addr);
// With BRIDGE_LOG on (config.h), they go out over the USB serial port.
// Off: LOG() prints nothing, but its arguments are still type-checked (so a
// log line that builds one way builds the other) and any function calls in
// them still run.
#pragma once
#include "config.h"

#if BRIDGE_LOG
#include "Adafruit_TinyUSB.h"
#define LOG(...) SerialTinyUSB.printf(__VA_ARGS__)
#else
__attribute__((format(printf, 1, 2))) static inline void
log_discard(const char *, ...) {}
#define LOG(...) log_discard(__VA_ARGS__)
#endif
