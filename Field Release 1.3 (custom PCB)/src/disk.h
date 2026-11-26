// What the phone/PC sees as its drive. Implemented by passthrough.cpp: the
// flash drive, read-only. A build environment can link a different
// implementation in its place (build_src_filter in platformio.ini).
#pragma once
#include <stdint.h>

// Initial capacity and "medium present"; called before usb_msc.begin()
void disk_begin(void);

// The drive passed the checks: show it to the phone/PC
void disk_present(uint8_t dev_addr, uint32_t block_count, uint32_t block_size);
// The drive was removed
void disk_withdraw(void);
bool disk_presented(void);

// When the phone/PC last read (millis()), 0 = not yet; for the LED
uint32_t disk_last_read_ms(void);

// Rejects a drive that stops answering, during a read or the drive checks.
// Call every loop().
void drive_timeout_task(void);

// TinyUSB MSC callbacks (registered in device_side.cpp)
int32_t disk_read_cb(uint32_t lba, void *buffer, uint32_t bufsize);
int32_t disk_write_cb(uint32_t lba, uint8_t *buffer, uint32_t bufsize);
bool disk_writable_cb(void);
