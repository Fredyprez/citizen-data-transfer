/*
 * The MIT License (MIT)
 *
 * Teensy 4.x (i.MX RT1062) port for Adafruit TinyUSB Arduino.
 *
 * TinyUSB's ChipIdea HS / EHCI drivers are written against NXP's MCUXpresso
 * SDK ("fsl_device_registers.h" + CMSIS). The Teensyduino core ships its own
 * register header (imxrt.h) instead, with different names. This header
 * supplies only the handful of SDK/CMSIS names those drivers actually use,
 * defined in terms of the Teensy core's own definitions.
 *
 * Every name here was taken from a grep of dcd_ci_hs.c, hcd_ci_hs.c,
 * ci_hs_imxrt.h and ehci.c at TinyUSB commit dcd2a4bd (the commit Adafruit
 * TinyUSB Arduino 3.7.7 bundles). If a future TinyUSB update uses a new SDK
 * name, the build fails loudly here rather than misbehaving.
 */

#ifndef TEENSY4_NXP_COMPAT_H_
#define TEENSY4_NXP_COMPAT_H_

#include <stdint.h>
#include "imxrt.h"

#ifndef __CORTEX_M
#define __CORTEX_M 7
#endif

// RT1062 has two USB 2.0 HS OTG controllers, each with its own PHY
#define FSL_FEATURE_SOC_USBHS_COUNT  2
#define FSL_FEATURE_SOC_USBPHY_COUNT 2

// Controller register blocks. TinyUSB rhport 0 = USB1 (Teensy micro-USB
// connector), rhport 1 = USB2 (Teensy 4.1 5-pin USB host header).
#define USB1_BASE IMXRT_USB1_ADDRESS
#define USB2_BASE IMXRT_USB2_ADDRESS

//--------------------------------------------------------------------+
// NVIC (CMSIS names -> Teensy core macros)
//--------------------------------------------------------------------+
typedef int32_t IRQn_Type;

#define USB_OTG1_IRQn IRQ_USB1
#define USB_OTG2_IRQn IRQ_USB2

static inline void NVIC_EnableIRQ(IRQn_Type irq) { NVIC_ENABLE_IRQ(irq); }
static inline void NVIC_DisableIRQ(IRQn_Type irq) { NVIC_DISABLE_IRQ(irq); }

//--------------------------------------------------------------------+
// USB PHY: ehci.c toggles the host disconnect detector through
// USBPHYx->CTRL_SET / CTRL_CLR. Offsets taken from Teensyduino imxrt.h
// (USBPHY1_PWD = offset000, USBPHY1_TX = offset010, USBPHY1_CTRL_SET =
// offset034, USBPHY1_CTRL_CLR = offset038): each register has plain / SET /
// CLR / TOG aliases 4 bytes apart, registers 0x10 apart.
//--------------------------------------------------------------------+
typedef struct {
  volatile uint32_t PWD, PWD_SET, PWD_CLR, PWD_TOG;     // 0x00
  volatile uint32_t TX, TX_SET, TX_CLR, TX_TOG;         // 0x10
  volatile uint32_t RX, RX_SET, RX_CLR, RX_TOG;         // 0x20
  volatile uint32_t CTRL, CTRL_SET, CTRL_CLR, CTRL_TOG; // 0x30
} teensy4_usbphy_t;

#define USBPHY1 ((teensy4_usbphy_t *)IMXRT_USBPHY1_ADDRESS)
#define USBPHY2 ((teensy4_usbphy_t *)IMXRT_USBPHY2_ADDRESS)

#define USBPHY_CTRL_ENHOSTDISCONDETECT_MASK USBPHY_CTRL_ENHOSTDISCONDETECT

//--------------------------------------------------------------------+
// D-cache maintenance (CMSIS names -> Teensy core helpers).
// ci_hs_imxrt.h only calls these for addresses outside DTCM
// (0x20000000-0x200FFFFF); Teensy's normal globals and stack live in DTCM
// (RAM1), so these fire only for DMAMEM/heap (RAM2) buffers.
//--------------------------------------------------------------------+
static inline void SCB_CleanDCache_by_Addr(void *addr, int32_t size) {
  arm_dcache_flush(addr, (uint32_t)size);
}

static inline void SCB_InvalidateDCache_by_Addr(void *addr, int32_t size) {
  arm_dcache_delete(addr, (uint32_t)size);
}

static inline void SCB_CleanInvalidateDCache_by_Addr(void *addr, int32_t size) {
  arm_dcache_flush_delete(addr, (uint32_t)size);
}

#endif
