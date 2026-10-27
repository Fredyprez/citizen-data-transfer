#pragma once
#include "Adafruit_TinyUSB.h"
#include "config.h"

#if BRINGUP_RAMDISK
#define DISK_BLOCK_NUM  16
#define DISK_BLOCK_SIZE 512
#endif

extern Adafruit_USBD_MSC usb_msc;
extern volatile bool s_reenumerate;
extern volatile uint32_t s_last_io_ms;

#if !BRINGUP_RAMDISK
extern volatile bool s_pt_ready;
void passthrough_present(uint8_t dev_addr, uint32_t block_count,
                         uint32_t block_size);
void passthrough_withdraw(void);
#endif

int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize);
int32_t msc_write_cb(uint32_t lba, uint8_t *buffer, uint32_t bufsize);
bool msc_writable_cb(void);
void msc_flush_cb(void);