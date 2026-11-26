// The status LED (README "Status LED"):
//   off                          no power, or no firmware
//   solid from power-up, no drive stuck in USB start-up (setup() lights it)
//   slow blink                   running, no drive
//   fast blink                   data being read
//   solid                        drive present and idle
//   double blink                 drive rejected; unplug the bridge to reset
#pragma once

void status_led_task(void); // every loop()
