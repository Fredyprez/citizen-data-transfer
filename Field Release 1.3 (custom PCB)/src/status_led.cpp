#include "status_led.h"
#include <Arduino.h>
#include "addons.h"
#include "board.h"
#include "disk.h"
#include "host_side.h"

namespace {

constexpr uint32_t kSlowBlinkMs = 500; // no drive: toggle every 500 ms
constexpr uint32_t kFastBlinkMs = 80;  // reading: toggle every 80 ms
// Keep fast-blinking this long after a read, so single reads show
constexpr uint32_t kReadShowMs = 150;

// Rejected: two 100 ms flashes, at 0 and 200 ms, every second
constexpr uint32_t kDoubleBlinkPeriodMs = 1000;
constexpr uint32_t kDoubleBlinkFlashMs = 100;
constexpr uint32_t kDoubleBlinkSecondAtMs = 200;

bool double_blink_on(uint32_t now) {
  uint32_t const t = now % kDoubleBlinkPeriodMs;
  return t < kDoubleBlinkFlashMs ||
         (t >= kDoubleBlinkSecondAtMs &&
          t < kDoubleBlinkSecondAtMs + kDoubleBlinkFlashMs);
}

bool reading(uint32_t now) {
  uint32_t const last = disk_last_read_ms();
  return addon_drive_busy() || (last != 0 && now - last < kReadShowMs);
}

} // namespace

void status_led_task(void) {
  static uint32_t last_toggle = 0;
  static bool led = false;
  uint32_t const now = millis();

  // Toggle the LED every period_ms
  auto blink = [now](uint32_t period_ms) {
    if (now - last_toggle >= period_ms) {
      last_toggle = now;
      led = !led;
      led_write(led);
    }
  };

  if (drive_rejected()) {
    led_write(double_blink_on(now));
  } else if (reading(now)) {
    blink(kFastBlinkMs);
  } else if (drive_addr()) {
    led_write(true);
  } else {
    blink(kSlowBlinkMs);
  }
}
