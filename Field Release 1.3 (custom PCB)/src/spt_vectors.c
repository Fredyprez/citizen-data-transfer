// Arm vector table at 0x60002000 for NXP's Secure Provisioning Tool (SPT),
// placed there by ld/imxrt1062_spt.ld. SPT reads the initial stack pointer
// and the reset handler from it to build the IVT. Only these two entries are
// needed: the Teensy core sets up its real vector table in RAM at start-up.
extern unsigned long _estack;
extern void ResetHandler(void);

__attribute__((section(".spt_vectors"), used))
const void *const spt_vectors[2] = {&_estack, (const void *)ResetHandler};
