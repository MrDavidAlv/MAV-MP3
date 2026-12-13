/* PERSISTENT SETTINGS: your companion (ONE of the 11), its name, your name, colour, accessories, background, the game
 * records and the interface options. They live in RAM (cfg) and are stored in the firmware's settings area in flash
 * (PSMP, key CFG_KEY) through the cpu0 messenger (platform/cpu0.h: psmp_get 0xD7862C / psmp_set 0xD78640), so they
 * survive power-off. Read at boot (mav.h waits up to 1.5 s on the boot screen) and saved when leaving an app that
 * changed them. 64 bytes with a checksum; missing or invalid → defaults. */
#ifndef MAV_CONFIG_H
#define MAV_CONFIG_H
#include <stdint.h>
#include "../gfx/theme.h"

#define CFG_KEY "mp3ui_amigo"
#define CFG_MAGIC 0x4F474D41u                     /* "AMGO" */
#define CFG_VER 1
#define NAME_GLYPHS 10                            /* names: up to 10 letters (ñ and accents take 2 bytes) */
#define NAME_BYTES 22
enum { ACC_GLASSES = 1, ACC_SCARF = 2, ACC_HAT = 4 };
#define BG_N 12                                   /* backgrounds: one scene per companion, plain (9), plains (10) and Nariño (11) */
#define BG_PLAIN 9                                 /* (kept at 9 so saved settings keep their meaning) */
static inline int sp_bg(int sp) { return sp < BG_PLAIN ? sp : sp + 1; }                          /* each companion's own scene */
static inline int bg_sp(int bg) { return bg < BG_PLAIN ? bg : bg > BG_PLAIN ? bg - 1 : -1; }    /* which companion's scene (−1 = plain) */
#define TINT_N 9                                  /* 0 = the companion's original colours */

#define CFG_USER_DEFAULT "mrdavidalv"                /* default owner name (shown in greetings and the status bar) */
#define CFG_USER_OLD     "mario"                     /* the previous default: migrated once at boot (mav.h) */

typedef struct {
	uint32_t magic;
	uint8_t ver, sp, color, acc;
	uint8_t bg, opt[3];                           /* options: opt[0] = interface colour (bits 0–3), default player
	                                                 view (4–5) and language (6–7) · opt[1] = screen-off delay (0 = default, else index+1;
	                                                 bit 7 = Bluetooth switched off)
	                                                 · opt[2] = brightness in tenths (0 = default 50 %). Formerly padding (0). */
	char pet[NAME_BYTES], user[NAME_BYTES];
	uint16_t best[3];                             /* records: snake, stack (points) · maze (levels) */
	uint16_t sum;
} cfg_t;
_Static_assert(sizeof(cfg_t) == 64, "cfg_t debe medir 64 bytes (lo guarda la PSMP)");

static cfg_t cfg, cfg_io;                         /* cfg_io: what the cpu0 messenger reads/writes */
static int cfg_dirty;                             /* something changed and must be saved */

/* body colour (pastel) and shade for each tint */
static const uint16_t tint_c[TINT_N][2] = {
	{0, 0}, {HEXC(0x9fe7ff), HEXC(0x49b8ec)}, {HEXC(0xffb3cf), HEXC(0xe0789f)}, {HEXC(0xcab8ff), HEXC(0x9b82e8)},
	{HEXC(0xa8f0c8), HEXC(0x5cbf8a)}, {HEXC(0xffe08a), HEXC(0xd8ac45)}, {HEXC(0xffa58a), HEXC(0xd9705a)},
	{HEXC(0xf4f6f8), HEXC(0xc9d1db)}, {HEXC(0x9aa4b2), HEXC(0x6b7584)}};

#define SCR_OFF_N 6
static const uint16_t scr_off_s[SCR_OFF_N] = {15, 30, 60, 120, 300, 0};    /* seconds; 0 = never */
#define SCR_OFF_DEF 2                                                    /* 1 min */
#define BRIGHT_DEF 5                                                     /* 50 % (the firmware default) */
static int cfg_theme(void) { int t = cfg.opt[0] & 15; return t < THEME_N ? t : 0; }
static int cfg_view(void) { return (cfg.opt[0] >> 4 & 3) % 3; }
static int cfg_scr_off(void) { int v = cfg.opt[1] & 0x7F; return v >= 1 && v <= SCR_OFF_N ? v - 1 : SCR_OFF_DEF; }
static int cfg_bt_off(void) { return cfg.opt[1] >> 7; }                  /* Bluetooth switched off by you (opt[1] bit 7) */
static void cfg_set_bt_off(int off) { cfg.opt[1] = (uint8_t)((cfg.opt[1] & 0x7F) | (off ? 0x80 : 0)); }
static int cfg_bright(void) { int v = cfg.opt[2]; return v >= 1 && v <= 10 ? v : BRIGHT_DEF; }   /* ×10 % */
static void cfg_set_theme(int t) { cfg.opt[0] = (uint8_t)((cfg.opt[0] & 0xF0) | t); }
static void cfg_set_view(int v) { cfg.opt[0] = (uint8_t)((cfg.opt[0] & 0x0F) | v << 4); }
static void cfg_set_scr_off(int i) { cfg.opt[1] = (uint8_t)((cfg.opt[1] & 0x80) | (i + 1)); }
static void cfg_set_bright(int b) { cfg.opt[2] = (uint8_t)b; }
static int cfg_lang(void) { return cfg.opt[0] >> 6 & 3; }                 /* language: 0 Spanish · 1 en · 2 pt · 3 fr */
static void cfg_set_lang(int l) { cfg.opt[0] = (uint8_t)((cfg.opt[0] & 0x3F) | (l & 3) << 6); }
static void cfg_copy_str(char *d, const char *s, int n) { int i = 0; while (s[i] && i < n - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static uint16_t cfg_calc(const cfg_t *c) {
	const uint8_t *p = (const uint8_t *)c; uint16_t s = 0x5A5A;
	for (unsigned i = 0; i < sizeof(cfg_t) - 2; i++) s = (uint16_t)((s << 1 | s >> 15) ^ p[i]);
	return s;
}
static int cfg_ok(const cfg_t *c, int nsp) {
	return c->magic == CFG_MAGIC && c->ver == CFG_VER && c->sp < nsp && c->color < TINT_N && c->bg < BG_N && c->acc < 8 &&
	       c->pet[0] && c->user[0] && c->sum == cfg_calc(c);
}
static void cfg_defaults(cfg_t *c, int sp, const char *pet) {
	uint8_t *p = (uint8_t *)c; for (unsigned i = 0; i < sizeof(cfg_t); i++) p[i] = 0;
	c->magic = CFG_MAGIC; c->ver = CFG_VER; c->sp = (uint8_t)sp; c->bg = (uint8_t)sp_bg(sp);
	cfg_copy_str(c->pet, pet, NAME_BYTES); cfg_copy_str(c->user, CFG_USER_DEFAULT, NAME_BYTES);
}
static int cfg_glyphs(const char *s) {            /* number of letters (UTF-8) */
	int n = 0; for (; *s; s++) if ((*s & 0xC0) != 0x80) n++;
	return n;
}
#endif
