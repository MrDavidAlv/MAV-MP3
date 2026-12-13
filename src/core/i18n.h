/* LANGUAGES: Spanish (the source language of every string in the code), English, Portuguese and French. The UI
 * translates WHILE DRAWING: text() and text_len() (gfx/font.h) and everything that draws letter by letter (speech
 * bubbles, clipped text, marquees) pass each string through tr(): FNV-1a hash of the Spanish text → binary search in the
 * language table of the pack built by tools/i18n.py from core/strings.tsv (on the player it lives in flash, XIP
 * 0xDD0000 = flash 0x1D0000). Composite strings ("records of " + name) are translated piece by piece. Without a valid
 * pack (or in Spanish) the text is shown as is. */
#ifndef MAV_I18N_H
#define MAV_I18N_H
#include <stdint.h>

#define LANG_N 4                                  /* 0 Spanish · 1 English · 2 Portuguese · 3 French */
static uint8_t ui_lang;
#define LANG_PACK ((const uint8_t *)0xDD0000)
#define LANG_MAX 0x2C000                          /* up to the PSMP (flash 0x1FC000) */
static int8_t lang_valid = -1;                    /* -1 not checked yet · 0 invalid · 1 valid */

static uint32_t lang_rd(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int lang_check(void) {                     /* header {"LANG", version 1, string count, size, CRC-32} and CRC of the body */
	const uint8_t *p = LANG_PACK;
	if (p[0] != 'L' || p[1] != 'A' || p[2] != 'N' || p[3] != 'G' || p[4] != 1 || p[5] != 0) return 0;
	uint32_t n = (uint32_t)p[6] | (uint32_t)p[7] << 8, len = lang_rd(p + 8);
	if (!n || n > 4000 || len < 3 * n * 8 || 16 + len > LANG_MAX) return 0;
	uint32_t c = 0xFFFFFFFFu;
	for (uint32_t i = 0; i < len; i++) { c ^= p[16 + i]; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1))); }
	return ~c == lang_rd(p + 12);
}
static const char *tr(const char *s) {
	if (!ui_lang || ui_lang >= LANG_N || !s || !*s) return s;
	if (lang_valid < 0) lang_valid = (int8_t)lang_check();
	if (!lang_valid) return s;
	const uint8_t *p = LANG_PACK;
	uint32_t n = (uint32_t)p[6] | (uint32_t)p[7] << 8, len = lang_rd(p + 8), h = 0x811C9DC5u;
	for (const char *q = s; *q; q++) { h ^= (uint8_t)*q; h *= 0x01000193u; }
	const uint8_t *tab = p + 16 + (uint32_t)(ui_lang - 1) * n * 8;
	int lo = 0, hi = (int)n - 1;
	while (lo <= hi) {
		int m = (lo + hi) >> 1;
		uint32_t hm = lang_rd(tab + m * 8);
		if (hm == h) { uint32_t o = lang_rd(tab + m * 8 + 4); return o >= 16 && o < 16 + len ? (const char *)(p + o) : s; }
		if (hm < h) lo = m + 1; else hi = m - 1;
	}
	return s;
}
#endif
