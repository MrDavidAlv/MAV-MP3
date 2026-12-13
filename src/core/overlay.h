/* ON-DEMAND LOADING FROM FLASH. The UI's RAM (0x851000–0x867400) cannot hold everything, so what is not always needed
 * lives in the image's TAIL in flash (XIP OVL_TAIL = flash 0x1B4000, placed by tools/mkimage.py) and is copied to RAM
 * only when used:
 *   - COMPANIONS: each one's drawing (.ovp_dN) and scene (.ovp_sN) in two RAM slots; only the chosen companion and
 *     background are loaded (all of them together took 11.5 KB).
 *   - APPS (games, companion, settings, tuner...): into LVGL's draw buffer (0x825A50–0x82AA50, 20 KB; LVGL never draws
 *     while MAV runs), one at a time, starting with their app_api_t table. Their state resets when opened.
 * device/mav.ld places them (OVERLAY, NOCROSSREFS: a chunk cannot call another one sharing its address), mav_entry
 * checks the CRC of the whole tail against the header (tools/mkheader.py) and every copy is verified by reading the
 * flash again. OSEC(".section") marks what goes in each chunk. */
#ifndef MAV_OVERLAY_H
#define MAV_OVERLAY_H
#include <stdint.h>
#define OSEC(s) __attribute__((section(s)))
#define OSTR(sec, s) (__extension__({ static const char s_[] OSEC(sec) = s; s_; }))
#define OVL_TAIL 0xDB4000u

typedef struct { uint32_t magic; void (*enter)(uint32_t); int (*input)(int, uint32_t); void (*tick)(uint32_t); int (*busy)(void); } app_api_t;
#define APP_MAGIC 0x41505030u                     /* "0PPA" + id */
#define PET_MAGIC 0x50455430u                     /* "0TEP" + 16 × (0 drawing, 1 scene) + species */
enum { APP_ID_GAMES, APP_ID_COMPANION, APP_ID_SETTINGS, APP_ID_DIAG, APP_ID_3D, APP_ID_ARCADE, APP_ID_TUNER, APP_ID_ABOUT, APP_ID_N };
/* an app may ask to open another one when it exits (games → toom, in its own chunk) and come back later (mav.h) */
static int app_next = -1;
static int games_ret_sel = -1;                    /* back in the games list: the row that was selected */
static uint16_t arc_best[2];                      /* records of fly and bounce (apps/arcade.h; RAM only: no room left in cfg_t) */

static uint32_t ovl_crc32(const volatile uint8_t *p, uint32_t n) {
	uint32_t c = 0xFFFFFFFFu;
	while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1))); }
	return ~c;
}
static int ovl_tail_ok;                           /* set by mav_entry (tail CRC = header CRC) */
/* copy a chunk from flash to RAM and verify it by reading again (retried if cpu0 writes the flash meanwhile) */
static int ovl_copy(uint8_t *dst, const uint8_t *src, uint32_t n) {
	if (!ovl_tail_ok) return 0;
	for (int t = 0; t < 3; t++) {
		for (uint32_t i = 0; i < n; i += 4) *(volatile uint32_t *)(dst + i) = *(const volatile uint32_t *)(src + i);
		uint32_t i = 0;
		while (i < n && *(volatile uint32_t *)(dst + i) == *(const volatile uint32_t *)(src + i)) i += 4;
		if (i >= n) { __asm volatile("dsb\n\tisb" ::: "memory"); return 1; }
	}
	return 0;
}
#endif
