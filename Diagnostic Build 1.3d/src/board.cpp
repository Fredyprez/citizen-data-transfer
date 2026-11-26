#include "board.h"
#include <Arduino.h>
#include "Adafruit_TinyUSB.h"

#ifdef CUSTOM_PCB
// Status LED on pad GPIO_B1_08 (DDD Pin Configurations), not a Teensy pin.
// The Teensy core moves GPIO2 onto the fast GPIO7, so B1_08 = GPIO7 bit 24.
// Assumes high = on.
static constexpr uint32_t kLedBit = 1u << 24;

void led_begin(void) {
  IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_08 = 5; // ALT5 = GPIO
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
