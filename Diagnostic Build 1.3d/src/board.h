// The board the firmware runs on: a Teensy 4.1 (default) or the team's
// custom RT1062 PCB (-DCUSTOM_PCB). Everything board-specific is here.
#pragma once
#include <stdint.h>

constexpr uint8_t kDeviceRhport = 0; // USB1: the phone/PC
constexpr uint8_t kHostRhport = 1;   // USB2: the flash drive

void led_begin(void);
void led_write(bool on);

// 5 V to the flash drive. Off cuts the drive's power.
void host_power(bool on);
