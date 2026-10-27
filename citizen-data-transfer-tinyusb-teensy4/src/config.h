#pragma once
// Device-side mode:
//   default            = PASSTHROUGH: the phone/PC sees the flash drive on the
//                        host port, block for block, read-only
//   BRINGUP_RAMDISK=1  = the old 8 KB FAT12 RAM test disk (diagnostics)
#ifndef BRINGUP_RAMDISK
#define BRINGUP_RAMDISK 0
#endif
#ifndef BRINGUP_WRITABLE_RAMDISK
#define BRINGUP_WRITABLE_RAMDISK 0
#endif

