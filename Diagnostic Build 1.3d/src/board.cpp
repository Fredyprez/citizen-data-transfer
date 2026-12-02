#include "board.h"
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"

#ifdef CUSTOM_PCB
// Status LED: the middle LED, pad GPIO_B1_09 (DDD Pin Configurations), not a
// Teensy pin. The Teensy core moves GPIO2 onto the fast GPIO7, so B1_09 =
// GPIO7 bit 25. Assumes high = on.
static constexpr uint32_t kLedBit = 1u << 25;

void led_begin(void) {
  IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_09 = 5; // ALT5 = GPIO
  GPIO7_GDIR |= kLedBit;
}

void led_write(bool on) {
  if (on) {
    GPIO7_DR_SET = kLedBit;
  } else {
    GPIO7_DR_CLEAR = kLedBit;
  }
}
#else
static constexpr uint8_t kLedPin = 13; // the Teensy's orange LED

void led_begin(void) { pinMode(kLedPin, OUTPUT); }

void led_write(bool on) { digitalWrite(kLedPin, on); }
#endif

// The switch itself is in the TinyUSB Teensy 4 port: GPIO_EMC_40 on both
// boards (Teensy 4.1 host-port power, the PCB's TPD3S014 enable).
void host_power(bool on) { TinyUSB_Port_SetHostVbus(on); }
