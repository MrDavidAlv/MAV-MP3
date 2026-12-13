/* LOADER (in flash, XIP 0xD8F000), running inside the firmware's graphics task (live firmware):
 * 1) the FLASH COPY of MAV (zone +0x12000 = flash 0x19D000 = XIP 0xD9D000, placed by tools/mkimage.py): boots with or
 *    without an SD card; 2) only if that copy is damaged, "0:\\MP3UI.BIN" from the SD (the firmware's FatFs).
 * Copies it to free RAM (0x851000), checks the header and the CRC32 and calls its entry point (which installs MAV and
 * returns 1). 0 = no valid image.
 * No .data or .bss (it lives in flash): only the stack and the firmware's malloc.
 * MP3UI.BIN header (at its start, 0x851000): {'MP3U', entry, size, crc32 (of the rest), bss_end, version}. */
#include <stdint.h>

#define IMG 0x851000u
#define IMG_END 0x867400u                                   /* end of MAV (above it: loading screen and state) */
#define f_open  ((int (*)(void *, const char *, uint32_t))0xD71ED1)
#define f_read  ((int (*)(void *, void *, uint32_t, uint32_t *))0xD72215)
#define f_close ((int (*)(void *))0xD72769)
#define fw_malloc ((void *(*)(uint32_t))0x81B491)
#define fw_free ((void (*)(void *))0x81B509)

typedef struct { uint32_t magic, entry, size, crc, bss_end, ver; } hdr_t;
#define IMG_FLASH 0xD9D000u                                 /* copy of MP3UI.BIN in flash (flash 0x19D000) */

static uint32_t crc32(const uint8_t *p, uint32_t n) {
	uint32_t c = 0xFFFFFFFFu;
	while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1))); }
	return ~c;
}

static int image_valid(uint32_t size) {                          /* the image already copied to IMG */
	const hdr_t *h = (const hdr_t *)IMG;
	if (h->magic != 0x5533504Du || h->size != size || h->bss_end < IMG + size || h->bss_end > IMG_END ||
	    h->entry < IMG + sizeof(hdr_t) || h->entry >= IMG + size) return 0;
	return crc32((const uint8_t *)IMG + sizeof(hdr_t), size - sizeof(hdr_t)) == h->crc;
}

/* FIRST the flash copy; the SD only if the flash copy is invalid. So at boot cpu1 never touches cpu0's FatFs (reading
 * MP3UI.BIN from the SD while the firmware scans the card could break the scan and leave the library with 0 songs) and
 * nothing depends on the SD being ready. Updating MAV = bootloader mode + `make flash`. */
__attribute__((section(".text.entry"), used))
int mav_load(void) {
	uint32_t size = ((const hdr_t *)IMG_FLASH)->size;
	int ok = 0;
	if (size >= sizeof(hdr_t) + 16 && size <= IMG_END - IMG) {
		for (uint32_t i = 0; i < size; i += 4) *(volatile uint32_t *)(IMG + i) = *(const volatile uint32_t *)(IMG_FLASH + i);
		ok = image_valid(size);
	}
	if (!ok) {                                              /* flash copy damaged: use the one on the SD */
		uint8_t *fp = fw_malloc(0x258);
		uint32_t got = 0;
		size = 0;
		if (!fp) return 0;
		if (f_open(fp, "0:\\MP3UI.BIN", 1) == 0) {
			size = *(volatile uint32_t *)(fp + 0x10);
			if (size >= sizeof(hdr_t) + 16 && size <= IMG_END - IMG &&
			    f_read(fp, (void *)IMG, size, &got) == 0 && got == size) ok = 1;
			f_close(fp);
		}
		fw_free(fp);
		if (!ok || !image_valid(size)) return 0;
	}
	__asm volatile("dsb\n\tisb" ::: "memory");
	return ((int (*)(void))(((const hdr_t *)IMG)->entry | 1))();
}

/* AUTOSTART (XIP 0xD8F400): called by home_hook every time the firmware creates its home page.
 *  - If MAV is already running or waiting (LVGL's refresh task no longer has its original function) → nothing.
 *  - No safe mode: the safety net is the chip's bootloader mode.
 *  - Try to load right away (flash or SD). If that is not possible yet, the stock UI is NOT shown: LVGL's refresh task
 *    becomes deferred_refresh (our loading screen) and the key task keys_blocked; retried every 0.4 s. Only if after 30 s
 *    neither the flash copy nor the SD is valid does the stock UI come back (emergency).
 * State in RAM at 0x867F00 and the loading-screen buffer at 0x867400 (MAV must end below: IMG_END). */
#define AA ((volatile uint32_t *)0x867F00)        /* [0] active [1] t0 [2] attempts [3] last attempt [4] key-task node
                                                     [5] band [6] safe [7] firmware home created [8] LCD busy since */
#define SPL ((volatile uint16_t *)0x867400)       /* 128×8 pixels */
#define CB_REFR 0x80B715u
#define CB_INDEV 0x809FCBu
#define ADC1 (*(volatile uint32_t *)(0x40096000u + 0x24 + 0x10))
#define LCD_BUSY (*(volatile uint8_t *)(0x820B34 + 0x16))
#define fw_lcd_draw ((void (*)(uint32_t, uint32_t, uint32_t, uint32_t, volatile void *, uint32_t))0x8083F1)
#define SW(c) ((uint16_t)(((c) >> 8) | ((c) << 8)))  /* the LCD DMA sends the high byte first */
/* The loading screen IS the boot screen (src/pets/boot.h → loader/bootimage.bin, 128x160 RGB565 LE in the free zone:
 * flash 0x193000 = XIP 0xD93000, the same image the firmware shows at power-on) plus the filling bar.
 * bootimage.h gives the position of the bar. */
#include "bootimage.h"
#define BOOT_IMG ((const uint16_t *)0xD93000)
#define BAR_B0 (BOOT_BAR_Y / 8)                     /* 8 px bands that contain the bar */
#define BAR_B1 ((BOOT_BAR_Y + BOOT_BAR_H - 1) / 8)

/* loading screen: the boot image with the bar filling up; one 8 px band per call (never blocks).
 * First it repaints all 20 bands (in case something drew over the boot image), then only the bar bands. */
static void loading_screen(uint32_t now) {
	if (LCD_BUSY) return;
	uint32_t b = AA[5];
	if (b >= 20) b = BAR_B0 + (b - 20) % (BAR_B1 - BAR_B0 + 1);
	int inner = BOOT_BAR_W - 2;
	int fill = (int)((now - AA[1]) / 40 % (uint32_t)(inner + 1));
	for (int y = 0; y < 8; y++) {
		int yy = (int)b * 8 + y;
		int in_bar = yy > BOOT_BAR_Y && yy < BOOT_BAR_Y + BOOT_BAR_H - 1;
		for (int x = 0; x < 128; x++) {
			uint16_t c = BOOT_IMG[yy * 128 + x];
			if (in_bar && x > BOOT_BAR_X && x < BOOT_BAR_X + BOOT_BAR_W - 1 && x - BOOT_BAR_X - 1 < fill) c = BOOT_BAR_FILL;
			SPL[y * 128 + x] = SW(c);
		}
	}
	fw_lcd_draw(0, b * 8, 128, 8, SPL, 1);
	AA[5] = AA[5] + 1;
}

__attribute__((section(".text.auto4"), used))
void keys_blocked(void *task) { (void)task; }            /* keys: the hidden stock UI receives nothing */

/* 1) if the screen is busy, just wait (and rescue the driver if the end-of-DMA notice was lost, like device/entry.c);
 * 2) on an attempt round nothing is drawn, so the loader runs with the screen idle; 3) attempts start once the firmware
 * has created its home page (the SD is indexed by then) or, if that never happens, after 15 s. */
__attribute__((section(".text.auto4"), used))
void deferred_refresh(void *task) {                            /* instead of LVGL's refresh (every ~1 ms) */
	volatile uint32_t *t = (volatile uint32_t *)task;
	uint32_t now = t[1];
	((void (*)(uint32_t))0xB7F1)(0);                    /* feed the watchdog (ROM) */
	if (LCD_BUSY) {                                    /* our previous band is still being sent */
		if (!AA[8]) AA[8] = now | 1;
		else if (now - AA[8] > 300u) {                 /* 0.3 s: the end-of-DMA notice was lost → rescue */
			*(volatile uint8_t *)(0x820B34 + 0x16) = 0;   /* busy */
			*(volatile uint32_t *)0x820B34 = 0;           /* bytes left */
			*(volatile uint8_t *)(0x823714 + 0x14) = 0;   /* DMA channel in use */
			AA[8] = 0;
		}
		return;
	}
	AA[8] = 0;
	int ready = AA[7] || now - AA[1] >= 15000u;
	if (!ready || now - AA[3] < 400u) { loading_screen(now); return; }
	AA[3] = now;                                       /* attempt round: screen idle, nothing drawn */
	AA[2]++;
	volatile uint32_t *ind = (volatile uint32_t *)AA[4];
	t[2] = CB_REFR; if (ind) ind[2] = CB_INDEV;        /* mav_entry looks for the original functions */
	if (mav_load()) { AA[0] = 0; return; }            /* it started! (mav_entry already installed its own) */
	if (AA[2] >= 75) { AA[0] = 0; return; }           /* 30 s without a valid image (neither SD nor flash): stock UI, emergency */
	t[2] = (uint32_t)deferred_refresh; if (ind) ind[2] = (uint32_t)keys_blocked;
}

/* switch to "waiting": loading screen instead of LVGL's refresh, and the stock UI's keys blocked */
__attribute__((section(".text.auto4"), used))
__attribute__((noinline)) static void start_waiting(volatile uint32_t *refr, volatile uint32_t *ind, uint32_t home_ready) {
	AA[0] = 1; AA[1] = refr[1]; AA[2] = 0; AA[3] = refr[1]; AA[4] = (uint32_t)ind; AA[5] = 0;
	AA[7] = home_ready; AA[8] = 0;
	refr[2] = (uint32_t)deferred_refresh;                      /* the stock UI is no longer drawn */
	if (ind) ind[2] = (uint32_t)keys_blocked;
}

__attribute__((section(".text.auto"), used))
int autostart(void) {
	volatile uint32_t *ll = (volatile uint32_t *)0x821878;
	uint32_t n_size = ll[0], node = ll[1];
	volatile uint32_t *refr = 0, *ind = 0;
	for (int k = 0; node && k < 32; k++) {
		volatile uint32_t *t = (volatile uint32_t *)node;
		if (t[2] == CB_REFR) refr = t;
		if (t[2] == CB_INDEV) ind = t;
		node = *(volatile uint32_t *)(node + n_size + 4);
	}
	if (!refr) { if (AA[0] == 1) AA[7] = 1; return 0; }   /* already running or waiting: the home page exists → load */
	if (mav_load()) return 1;                          /* straight to MAV (flash or SD) */
	start_waiting(refr, ind, 1);
	return 0;
}

/* TAKE THE SCREEN (XIP 0xD8F600): called by page_hook for every page the firmware creates. On the first boot page
 * (0 home, 53/54 database) it puts up our loading screen and blocks the stock UI's keys (deferred_refresh/keys_blocked);
 * deferred_refresh loads MAV as soon as the firmware has created its home page. Other pages (e.g. 63, charging while
 * switched off): nothing. */
__attribute__((section(".text.auto3"), used))
void take_screen(int id) {
	if (id != 0 && id != 53 && id != 54) return;
	volatile uint32_t *ll = (volatile uint32_t *)0x821878;
	uint32_t n_size = ll[0], node = ll[1];
	volatile uint32_t *refr = 0, *ind = 0;
	for (int k = 0; node && k < 32; k++) {
		volatile uint32_t *t = (volatile uint32_t *)node;
		if (t[2] == CB_REFR) refr = t;
		if (t[2] == CB_INDEV) ind = t;
		node = *(volatile uint32_t *)(node + n_size + 4);
	}
	if (!refr) return;                                 /* already ours (or waiting) */
	start_waiting(refr, ind, 0);
}
