// When the bridge is connected to the phone/PC (USB1), and the rejection
// action:
//   - connected once a drive is presented;
//   - if BRIDGE_ATTACH_WITHOUT_DRIVE_MS is set (config.h): with no drive
//     since power-up, also connected after that long ("no medium");
//   - removing the drive disconnects until the next drive passes the checks,
//     so the phone drops it like a removed USB stick (an iPhone ignored a
//     50 ms and a 1 s disconnect and kept the removed drive in Files,
//     2026-11-12 and 11-15 traces);
//   - a rejected drive: its power is cut and the bridge stays disconnected
//     until it is unplugged.
#pragma once

void connection_begin(void); // after device_begin(): stay hidden for now
void connection_task(void);  // every loop()
