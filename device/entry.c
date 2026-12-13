/* MAV ON THE PLAYER (MP3UI.BIN): the flash loader copies it to RAM and calls mav_entry() inside the graphics task of
 * the LIVE firmware (music, SD card and Bluetooth keep running underneath).
 *   - Screen: replaces LVGL's refresh task (cb 0x80B715) with ui_hook(): LVGL stops painting and MAV draws through the
 *     firmware's own 0x8083F0 (DMA, without touching the LCD configuration).
 *   - Keys: replaces LVGL's key-reading task (cb 0x809FCB) with key_hook(): the hidden firmware no longer receives
 *     keys; MAV reads the ADC (as in keys.h, without the PMU) plus what the firmware's input device reports.
 *   - Exit: hold MENU 4 s → reboot, except while playing a game (in the maze MENU = up).
 *   - Companions, scenes and apps are loaded on demand from the TAIL in flash (core/overlay.h, mav.ld).
 *   - TWO PROCESSORS: this runs on cpu1 (GuiVTask/LVGL). Database, SD, player, Bluetooth and the firmware's malloc
 *     belong to cpu0: they are requested from the cpu0_tick messenger (platform/fw.h) through the mailbox at 0x868000.
 * Header at the start (checked by the loader): {'MP3U', entry, size, crc32, bss_end, version}; tools/mkheader.py
 * fills in size and CRC. */
#define KEYS_NO_PMU
/* Keys: key_hook runs every 20 ms. One ADC reading per round: the key is decided by the minimum of 4 readings (80 ms)
 * and released after 3 idle readings in a row (60 ms). Reading 4 times in a row (always the same sample) made a loose
 * VOL contact (it reaches 0xE01, close to the 0xF00 threshold) count one press as several, so lists jumped 4–5 rows. */
#define KEY_DECIDE 4
#define KEY_RELEASE 3
#include "sys.h"
#include "keys.h"
#include "mav.h"

void *memset(void *d, int c, unsigned n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, unsigned n) { unsigned char *a = d; const unsigned char *b = s; while (n--) *a++ = *b++; return d; }

/* header: the loader checks the first 6 words; tail_* = size and CRC32 of the TAIL (core/overlay.h) in flash
 * (filled in by tools/mkheader.py; read through volatile because the compiler believes they are 0) */
typedef struct { uint32_t magic, entry, size, crc, bss_end, ver, tail_size, tail_crc; } hdr_t;
extern uint32_t __bss_end[];
int mav_entry(void);
__attribute__((section(".header"), used))
const hdr_t mp3ui_header = {0x5533504Du, (uint32_t)mav_entry, 0, 0, (uint32_t)__bss_end, 2, 0, 0};

#define TASK_LL   ((volatile uint32_t *)0x821878)
#define CB_REFR   0x80B715u                       /* lv_disp_refr_task */
#define CB_INDEV  0x809FCBu                       /* lv_indev_read_task */
#define LCD_BUSY  (*(volatile uint8_t *)(0x820B34 + 0x16))
#define FW_STATE  ((volatile uint8_t *)0x8201E0)
#define fw_lcd_draw ((void (*)(uint32_t, uint32_t, uint32_t, uint32_t, const void *, uint32_t))0x8083F1)

typedef void (*task_cb_t)(void *);
typedef struct { int16_t x, y; uint32_t key, btn; int16_t enc; uint8_t state; } indev_data_t;
static volatile uint32_t *refr_node, *indev_node;
static uint32_t now_ms, last_frame, last_bat, busy_since;

/* --- keys: a small queue between key_hook (every 20 ms) and ui_hook --- */
static uint8_t kq[8]; static int kq_w, kq_r;
static void kpush(int k) { int n = (kq_w + 1) & 7; if (n != kq_r) { kq[kq_w] = (uint8_t)k; kq_w = n; } }
static uint32_t vol_t0, menu_t0, vol_rep; static int vol_long;
uint32_t dbg_key, dbg_state;                     /* the last thing the firmware's input device reported (exploration) */

static void key_hook(void *task) {
	uint32_t now = ((volatile uint32_t *)task)[1];
	/* what the firmware sees (without passing it on to LVGL) */
	volatile uint32_t *indev = (volatile uint32_t *)((volatile uint32_t *)task)[3];
	if (indev && indev[1]) {
		indev_data_t d = {0, 0, 0, 0, 0, 0};
		for (int n = 0; n < 4; n++) {
			int more = ((int (*)(volatile void *, indev_data_t *))indev[1])(indev, &d);
			if (d.state) { if (dbg_key != d.key || !dbg_state) { if (d.key == 10) kpush(UI_K_OK); } }
			dbg_key = d.key; dbg_state = d.state;
			if (!more) break;
		}
	}
	/* ADC (decided by the minimum of the press, keys.h): one reading per round */
	int e = key_event();
	ui_held = key_state;                         /* held key (games: VOL = drop fast, slide, walk) */
	if (e == K_DOWN) { vol_t0 = now | 1; vol_long = 0; }
	else if (e) kpush(e);
	if (vol_t0) {
		if (key_state != K_DOWN) { if (!vol_long) kpush(UI_K_DOWN); vol_t0 = 0; }
		else if (!vol_long && now - vol_t0 >= UI_HOLD_MS) { vol_long = 1; vol_rep = now; kpush(UI_K_HOLD); }
		else if (vol_long && now - vol_rep >= UI_REPEAT_MS) { vol_rep = now; kpush(UI_K_REPEAT); }
	}
	if (key_state == K_UP && !ui_in_game()) { if (!menu_t0) menu_t0 = now | 1; else if (now - menu_t0 > 4000) { __asm volatile("cpsid i"); sys_reset(); } }
	else menu_t0 = 0;
}

static void ui_hook(void *task) {
	uint32_t now = ((volatile uint32_t *)task)[1];
	now_ms = now;
	if (now - last_frame < 33) return;                               /* ~30 fps */
	if (LCD_BUSY) {                                                  /* don't overwrite the previous transfer… */
		if (!busy_since) busy_since = now | 1;
		if (now - busy_since < 300) return;
		/* …unless it has taken 0.3 s: the end-of-DMA notice was lost → rescue the firmware's driver */
		*(volatile uint8_t *)(0x820B34 + 0x16) = 0;                  /* busy */
		*(volatile uint32_t *)0x820B34 = 0;                          /* bytes left */
		*(volatile uint8_t *)(0x823714 + 0x14) = 0;                  /* DMA channel B in use */
		fwd.recov++;
	}
	busy_since = 0;
	wdt_feed();
	fwd.frames++;
	last_frame = now;
	if (now - last_bat > 2000) {
		last_bat = now;
		int b = FW_STATE[0x27];
		home_set_battery(b > 100 ? 100 : b, FW_STATE[0x28] != 0);
	}
	while (kq_r != kq_w) { ui_input(kq[kq_r], now); kq_r = (kq_r + 1) & 7; }
	ui_tick(now);
	if (ui.dark) return;                                             /* screen asleep: nothing to the LCD (saves power) */
	if (dbg_state) { char b[8]; fmt_u(b, dbg_key, 1); text(UI_W - 4 - text_w(b, 1), UI_H - 9, b, 1, C_PINK); }   /* exploration */
	for (int i = 0; i < UI_W * UI_H; i++) fb[i] = (uint16_t)(fb[i] >> 8 | fb[i] << 8);
	fw_lcd_draw(0, 0, UI_W, UI_H, fb, 1);
}

int mav_entry(void) {
	bss_clear();
	{   /* the TAIL in flash (companions, scenes, apps): does it belong to this build? (if not, nothing is loaded from it) */
		const volatile hdr_t *h = (const volatile hdr_t *)0x851000;
		uint32_t n = h->tail_size;
		ovl_tail_ok = n >= 64 && n <= 0x48000 && ovl_crc32((const volatile uint8_t *)OVL_TAIL, n) == h->tail_crc;
	}
	/* clear the cpu0 mailbox and install the MESSENGER (platform/fw.h): MAV runs on cpu1; the database, the SD, the
	 * player and Bluetooth are requested from cpu0 through the mailbox (hooked into its MainTaskTimer) */
	{ volatile uint8_t *bx = (volatile uint8_t *)BOX; for (uint32_t k = 0; k < sizeof(box_t); k++) bx[k] = 0; }
	if (ovl_tail_ok) cpu0_install();                                 /* the messenger runs from the tail (.xip): only if
	                                                                   the tail is intact (otherwise the UI runs without it) */
	*(volatile uint32_t *)0xE000EDFC |= 1u << 24; *(volatile uint32_t *)0xE0001000 |= 1;   /* DWT: cycle counter */
	uint32_t n_size = TASK_LL[0], node = TASK_LL[1];
	for (int k = 0; node && k < 32; k++) {
		volatile uint32_t *t = (volatile uint32_t *)node;
		if (t[2] == CB_REFR) refr_node = t;
		if (t[2] == CB_INDEV) indev_node = t;
		node = *(volatile uint32_t *)(node + n_size + 4);
	}
	if (!refr_node) return 0;
	uint32_t now = refr_node[1];
	ui_init(now, now * 2654435761u ^ adc_read(0));
	int b = FW_STATE[0x27];
	home.battery = b > 100 ? 100 : b; home.charging = FW_STATE[0x28] != 0;
	last_frame = now - 100;
	refr_node[2] = (uint32_t)ui_hook;
	if (indev_node) indev_node[2] = (uint32_t)key_hook;
	return 1;
}
