/*
 * The MIT License (MIT)
 *
 * Teensy 4.x (i.MX RT1062) port for Adafruit TinyUSB Arduino.
 *
 * Hardware bring-up here is adapted from two pieces of code that are known
 * to work on this exact board, rather than from NXP's EVK BSP:
 *   - USB1 (device): Teensyduino cores/teensy4/usb.c, usb_init()
 *   - USB2 (host):   Teensyduino libraries/USBHost_t36/ehci.cpp,
 *                    USBHost::begin() (incl. the Teensy 4.1 VBUS switch)
 * Controller-level init (reset, USBMODE, queue heads, interrupts enable) is
 * left to TinyUSB's own dcd_ci_hs.c / hcd_ci_hs.c + ehci.c drivers.
 *
 * The approach to the Teensy side (USB_DISABLED + attachInterruptVector +
 * yield() override) follows vjmuzik/Adafruit_TinyUSB_TeensyCore (2020).
 * See REFERENCES.md in the project root for every source used.
 *
 * ---------------------------------------------------------------------
 * Portions adapted from Teensyduino cores/teensy4/usb.c and yield.cpp:
 *
 * Teensyduino Core Library
 * http://www.pjrc.com/teensy/
 * Copyright (c) 2019 PJRC.COM, LLC.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * 1. The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * 2. If the Software is incorporated into a build system that allows
 * selection among a list of target devices, then similar target
 * devices manufactured by PJRC.COM must be included in the list of
 * target devices and selectable in the same manner.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS
 * BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * ---------------------------------------------------------------------
 * Portions adapted from USBHost_t36 ehci.cpp:
 *
 * USB EHCI Host for Teensy 3.6
 * Copyright 2017 Paul Stoffregen (paul@pjrc.com)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include "tusb_option.h"

#if defined(TEENSYDUINO) && defined(__IMXRT1062__) &&                         \
    (CFG_TUD_ENABLED || CFG_TUH_ENABLED)

#include "Arduino.h"
#include "EventResponder.h"
#include "arduino/Adafruit_TinyUSB_API.h"
#include "tusb.h"

//--------------------------------------------------------------------+
// Interrupts: forward controller IRQs to TinyUSB
//--------------------------------------------------------------------+
static void teensy4_usb1_isr(void) { tusb_int_handler(0, true); }
static void teensy4_usb2_isr(void) { tusb_int_handler(1, true); }

// 3.0V LDO that powers both USB PHYs (same setting as Teensyduino usb_init)
static void teensy4_usb_phy_ldo_on(void) {
  PMU_REG_3P0 = PMU_REG_3P0_OUTPUT_TRG(0x0F) | PMU_REG_3P0_BO_OFFSET(6) |
                PMU_REG_3P0_ENABLE_LINREG;
}

//--------------------------------------------------------------------+
// Porting API: device on USB1
//--------------------------------------------------------------------+
void TinyUSB_Port_InitDevice(uint8_t rhport) {
  // Only USB1 is wired to the micro-USB connector
  if (rhport != 0) {
    return;
  }

  teensy4_usb_phy_ldo_on();

  // PLL3 (USB1 480 MHz) is already running: startup.c calls usb_pll_start()
  // unconditionally, even with USB_DISABLED.
  CCM_CCGR6 |= CCM_CCGR6_USBOH3(CCM_CCGR_ON);

  // The bootloader may have left USB1 running; reset it to a clean slate
  // (same check as Teensyduino usb_init()).
  if ((USBPHY1_PWD &
       (USBPHY_PWD_RXPWDRX | USBPHY_PWD_RXPWDDIFF | USBPHY_PWD_RXPWD1PT1 |
        USBPHY_PWD_RXPWDENV | USBPHY_PWD_TXPWDV2I | USBPHY_PWD_TXPWDIBIAS |
        USBPHY_PWD_TXPWDFS)) ||
      (USB1_USBMODE & USB_USBMODE_CM_MASK)) {
    USBPHY1_CTRL_SET = USBPHY_CTRL_SFTRST;
    USB1_USBCMD |= USB_USBCMD_RST;
    while (USB1_USBCMD & USB_USBCMD_RST) {
    }
    NVIC_CLEAR_PENDING(IRQ_USB1);
    USBPHY1_CTRL_CLR = USBPHY_CTRL_SFTRST;
    delay(25);
  }

  USBPHY1_CTRL_CLR = USBPHY_CTRL_CLKGATE;
  USBPHY1_PWD = 0;

  attachInterruptVector(IRQ_USB1, teensy4_usb1_isr);

  const tusb_rhport_init_t rh_init = {
      .role = TUSB_ROLE_DEVICE,
      .speed = TUD_OPT_HIGH_SPEED ? TUSB_SPEED_HIGH : TUSB_SPEED_FULL,
  };
  tusb_init(rhport, &rh_init);
}

//--------------------------------------------------------------------+
// Porting API: host on USB2
//--------------------------------------------------------------------+
void TinyUSB_Port_InitHost(uint8_t rhport) {
  // Only USB2 is wired to the Teensy 4.1 host header
  if (rhport != 1) {
    return;
  }

  teensy4_usb_phy_ldo_on();

  // Bring up PLL7 (USB2 480 MHz). Sequence copied from USBHost_t36's
  // USBHost::begin(); it mirrors Teensyduino's usb_pll_start() for PLL3.
  while (1) {
    uint32_t n = CCM_ANALOG_PLL_USB2;
    if (n & CCM_ANALOG_PLL_USB2_DIV_SELECT) {
      CCM_ANALOG_PLL_USB2_CLR = 0xC000; // get out of 528 MHz mode
      CCM_ANALOG_PLL_USB2_SET = CCM_ANALOG_PLL_USB2_BYPASS;
      CCM_ANALOG_PLL_USB2_CLR =
          CCM_ANALOG_PLL_USB2_POWER | CCM_ANALOG_PLL_USB2_DIV_SELECT |
          CCM_ANALOG_PLL_USB2_ENABLE | CCM_ANALOG_PLL_USB2_EN_USB_CLKS;
      continue;
    }
    if (!(n & CCM_ANALOG_PLL_USB2_ENABLE)) {
      CCM_ANALOG_PLL_USB2_SET = CCM_ANALOG_PLL_USB2_ENABLE;
      continue;
    }
    if (!(n & CCM_ANALOG_PLL_USB2_POWER)) {
      CCM_ANALOG_PLL_USB2_SET = CCM_ANALOG_PLL_USB2_POWER;
      continue;
    }
    if (!(n & CCM_ANALOG_PLL_USB2_LOCK)) {
      continue; // wait for lock
    }
    if (n & CCM_ANALOG_PLL_USB2_BYPASS) {
      CCM_ANALOG_PLL_USB2_CLR = CCM_ANALOG_PLL_USB2_BYPASS;
      continue;
    }
    if (!(n & CCM_ANALOG_PLL_USB2_EN_USB_CLKS)) {
      CCM_ANALOG_PLL_USB2_SET = CCM_ANALOG_PLL_USB2_EN_USB_CLKS;
      continue;
    }
    break; // PLL up and running
  }

  CCM_CCGR6 |= CCM_CCGR6_USBOH3(CCM_CCGR_ON);

  // USB2 PHY on. ENUTMILEVEL2/3 allow low/full-speed devices (and LS via a
  // FS hub) to work alongside high-speed ones.
  USBPHY2_CTRL_CLR = USBPHY_CTRL_SFTRST | USBPHY_CTRL_CLKGATE;
  USBPHY2_CTRL_SET = USBPHY_CTRL_ENUTMILEVEL2 | USBPHY_CTRL_ENUTMILEVEL3;
  USBPHY2_PWD = 0;

#if defined(ARDUINO_TEENSY41) || defined(CUSTOM_PCB)
  // Teensy 4.1 switches 5V to the host header's VBUS pin through a load
  // switch on GPIO_EMC_40 (GPIO8 bit 26). Without this the attached drive
  // gets no power. The custom PCB uses the same pad for the TPD3S014's EN.
  IOMUXC_SW_MUX_CTL_PAD_GPIO_EMC_40 = 5;      // ALT5 = GPIO
  IOMUXC_SW_PAD_CTL_PAD_GPIO_EMC_40 = 0x0008; // slow, weak drive
  GPIO8_GDIR |= (1u << 26);
  GPIO8_DR_SET = (1u << 26);
#endif

  delay(10);

  attachInterruptVector(IRQ_USB2, teensy4_usb2_isr);
  // tusb_init(rhport, host) is called next by Adafruit_USBH_Host::begin()
}

// Cut / restore 5V to the host port (Teensy 4.1 and custom PCB only). Lets
// firmware power-cycle an unresponsive or misbehaving drive.
void TinyUSB_Port_SetHostVbus(bool on) {
#if defined(ARDUINO_TEENSY41) || defined(CUSTOM_PCB)
  if (on) {
    GPIO8_DR_SET = (1u << 26);
  } else {
    GPIO8_DR_CLEAR = (1u << 26);
  }
#else
  (void)on;
#endif
}

//--------------------------------------------------------------------+
// Teensyduino's fault handler (startup.c, unused_interrupt_vector) polls
// usb_isr() for 8 s after a crash to flush the *stock* USB serial port,
// then reboots. With USB_DISABLED the stock usb.c doesn't provide it, so
// the link fails. TinyUSB can't be safely serviced from a fault context
// (tud_task() never runs there), so this is intentionally a no-op: after a
// crash the board just waits the 8 s and reboots, as it would anyway.
//--------------------------------------------------------------------+
extern "C" void usb_isr(void) {}

//--------------------------------------------------------------------+
// Porting API: misc
//--------------------------------------------------------------------+
void TinyUSB_Port_EnterDFU(void) {
  // Same as Teensyduino _reboot_Teensyduino_(): hand control back to the
  // Teensy bootloader so a new program can be uploaded.
  if (!(HW_OCOTP_CFG5 & 0x02)) {
    __disable_irq();
    asm("bkpt #251");
  }
  // Secure-mode Teensy (lockable, locked): no bootloader re-entry from
  // firmware; the Program button still works.
}

uint8_t TinyUSB_Port_GetSerialNumber(uint8_t serial_id[16]) {
  // OCOTP CFG0/CFG1 hold the chip's 64-bit unique ID
  uint32_t const uid[2] = {HW_OCOTP_CFG0, HW_OCOTP_CFG1};
  memcpy(serial_id, uid, sizeof(uid));
  return sizeof(uid);
}

//--------------------------------------------------------------------+
// yield(): Teensy's main() calls yield() after every loop(), and delay()
// calls it while waiting. Overriding it keeps both USB stacks serviced even
// while a sketch blocks.
//
// Device and host tasks have separate re-entry guards on purpose: a device
// callback (e.g. MSC read, running inside tud_task) may need to wait on
// the host stack (e.g. a read from the attached drive). With separate
// guards, yield() called from that wait still runs tuh_task() but will not
// re-enter tud_task().
//
// The Teensyduino duties of the stock weak yield() (serialEvent for
// HardwareSerial, EventResponder) are preserved below.
//--------------------------------------------------------------------+
void yield(void) {
#if CFG_TUD_ENABLED
  static volatile bool in_tud = false;
  if (!in_tud && tud_inited()) {
    in_tud = true;
    tud_task();
#if CFG_TUD_CDC
    TinyUSB_Device_FlushCDC();
#endif
    in_tud = false;
  }
#endif

#if CFG_TUH_ENABLED
  static volatile bool in_tuh = false;
  if (!in_tuh && tuh_inited()) {
    in_tuh = true;
    tuh_task();
    in_tuh = false;
  }
#endif

  const uint8_t check_flags = yield_active_check_flags;
  if (!check_flags) {
    return;
  }

  static volatile bool in_core = false;
  if (!in_core) {
    in_core = true;
    if (check_flags & YIELD_CHECK_HARDWARE_SERIAL) {
      HardwareSerialIMXRT::processSerialEventsList();
    }
    in_core = false;
  }

  if (check_flags & YIELD_CHECK_EVENT_RESPONDER) {
    EventResponder::runFromYield();
  }
}

#endif
