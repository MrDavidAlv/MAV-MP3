/* System helpers for code running from RAM on the SL6801. */
#ifndef SL6801_SYS_H
#define SL6801_SYS_H
#include <stdint.h>

/* Watchdog: the firmware feeds it by calling ROM 0xB7F0 with r0=0 (via 0x80698C). */
static inline void wdt_feed(void) { ((void (*)(uint32_t))(0xB7F0 | 1))(0); }

static inline void irq_disable(void) { __asm volatile("cpsid i" ::: "memory"); }

/* Zero the global variables (.bss): nobody else does it for us. */
extern uint32_t __bss_start[], __bss_end[];
static inline void bss_clear(void) {
	for (volatile uint32_t *p = __bss_start; p < __bss_end; p++) *p = 0;
}

/* Clean chip reset (SCB->AIRCR = SYSRESETREQ). */
__attribute__((noreturn)) static inline void sys_reset(void) {
	__asm volatile("dsb" ::: "memory");
	*(volatile uint32_t *)0xE000ED0C = 0x05FA0004u;
	__asm volatile("dsb" ::: "memory");
	for (;;) ;
}

/* Button ADC: 6 channels, result at 0x40096000 + 0x24 + 0x10*ch. */
#define ADC_BASE 0x40096000u
static inline uint32_t adc_read(int ch) {
	return *(volatile uint32_t *)(ADC_BASE + 0x24 + 0x10 * ch);
}

/* PMU (power chip): 8-bit registers through the MMIO port 0x40085000, same protocol as the firmware's pmu_read
 * (0x804FB0) / pmu_write (0x804F28). Only usable when the firmware is not running. */
#define PMU_PORT ((volatile uint32_t *)0x40085000)
static inline uint8_t pmu_rd(int reg) {
	PMU_PORT[0x104 / 4] = 0x40000061u | ((uint32_t)reg << 8);
	PMU_PORT[0x104 / 4] |= 0x80000000u;
	for (uint32_t n = 0; (int32_t)PMU_PORT[0x104 / 4] < 0; n++) if (n > 20000) return 0;
	return (uint8_t)PMU_PORT[0x10C / 4];
}
static inline void pmu_wr(int reg, uint8_t v) {
	PMU_PORT[0x108 / 4] = v;
	PMU_PORT[0x104 / 4] = 0x40000060u | ((uint32_t)reg << 8);
	PMU_PORT[0x104 / 4] |= 0x80000000u;
	for (uint32_t n = 0; (int32_t)PMU_PORT[0x104 / 4] < 0 && n < 20000; n++) ;
}

/* USB answer of the RUNRAM handler (in case the code returns). */
#define USB_DESC  0x800de8
#define USB_RET_SIZE (*(volatile uint16_t *)(USB_DESC + 6))
#define USB_RET_BUF  ((volatile uint32_t *)(USB_DESC + 8))

#endif
