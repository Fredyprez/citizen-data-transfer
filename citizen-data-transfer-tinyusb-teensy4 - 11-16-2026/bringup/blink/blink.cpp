// Custom-board bring-up test: blinks the top and middle LEDs alternately,
// every 0.5 s. Not part of the bridge firmware (env:custom_board_blink).
//
// Alternating means the test works whichever way the LEDs are wired: one of
// the two is always lit. Watch which LED lights when, to find out which
// level turns an LED on.
//
// The LED pads aren't Teensy pins, so they're set up with registers:
//   top LED    = pad GPIO_B1_08 = GPIO2 bit 24
//   middle LED = pad GPIO_B1_09 = GPIO2 bit 25
// The Teensy core's startup moves GPIO2 onto the fast GPIO7, so GPIO7 is
// written.
#include <Arduino.h>

void setup() {
  IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_08 = 5; // ALT5 = GPIO
  IOMUXC_SW_MUX_CTL_PAD_GPIO_B1_09 = 5;
  GPIO7_GDIR |= (1u << 24) | (1u << 25); // both outputs
  GPIO7_DR_SET = (1u << 25);             // middle high, top low
}

void loop() {
  GPIO7_DR_TOGGLE = (1u << 24) | (1u << 25); // swap them
  delay(500);
}
