/* ABOUT APP: who made MAV, in four pages.
 *   1 MAV       your companion, the name and what it stands for (Música · Amigo · Videojuegos), the version
 *   2 about me  the author and how MAV was made
 *   3 follow me the author's handle and networks, and a request for a star
 *   4 scan me   a QR code with the project's page (GitHub)
 * Keys: ⏮/⏭ previous/next page · CENTRE/VOL next page · MENU back to the menu. Pages slide in.
 * Loadable app (core/overlay.h): everything lives in the .ova_about chunk; its state resets when opened. */
#ifndef MAV_ABOUT_H
#define MAV_ABOUT_H
#include "menu.h"
#include "../core/overlay.h"
#include "../core/version.h"

#define AB_CODE  OSEC(".ova_about.text")
#define AB_ENTRY OSEC(".ova_about.text") __attribute__((noinline))
#define AB_DATA  OSEC(".ova_about.rodata")
#define AB_BSS   OSEC(".ova_about.data")
#define ABS(s) OSTR(".ova_about.rodata", s)

#define AB_PAGES 4
#define AB_W 122                                  /* paragraph width (px): 20 letters */
#define AB_SLIDE_MS 220

/* https://github.com/MrDavidAlv/MAV-MP3 as a QR code (version 3, error correction M): 29 rows, bit c = column c */
#define AB_QR_N 29
static const uint32_t ab_qr[AB_QR_N] AB_DATA = {
	0x1FC7397F, 0x105C5541, 0x1759FD5D, 0x1752445D, 0x1743C95D,
	0x10400041, 0x1FD5557F, 0x00157A00, 0x1D3B2DF9, 0x0DAE6E32,
	0x0587B7F4, 0x12F220A1, 0x10D12E4A, 0x1FCCE084, 0x1579A96F,
	0x158C8403, 0x023BD7CA, 0x0D0E7F17, 0x130E9A57, 0x06485F0F,
	0x0FF3FFE3, 0x03164100, 0x035BD97F, 0x191E5541, 0x13F9615D,
	0x10213D5D, 0x1DB2E65D, 0x16C4D841, 0x015C717F};

static struct { int page, dir; uint32_t t0, page_t0, blink_t0, next_blink; } ab AB_BSS;

/* ---------- text ---------- */
/* a centred paragraph, wrapped by words to AB_W (in the current language); returns the y below it */
static int AB_CODE ab_para(int y, const char *s, uint16_t c, int ox) {
	s = tr(s);
	while (*s) {
		while (*s == ' ') s++;
		if (!*s) break;
		const char *end = s, *p = s; int n = 0;
		for (;;) {                                                   /* add words while the line fits */
			const char *q = p; int k = n;
			if (q != s) { q++; k++; }                                  /* the space before the word */
			while (*q && *q != ' ') { glyph_next(&q); k++; }
			if (end != s && k * 6 - 1 > AB_W) break;
			end = q; n = k; p = q;
			if (!*q) break;
		}
		int x = 64 - (n * 6 - 1) / 2 + ox;
		while (s < end) { glyph_draw(x, y, glyph_next(&s), 1, c); x += 6; }
		y += 10;
	}
	return y;
}
/* a word whose first letter shines: M·úsica, A·migo, V·ideojuegos */
static void AB_CODE ab_initial(int y, const char *w, int ox) {
	const char *p = w; int n = 0;
	while (*p) { glyph_next(&p); n++; }
	int x = 64 - (n * 6 - 1) / 2 + ox;
	p = w;
	for (int i = 0; *p; i++, x += 6) glyph_draw(x, y, glyph_next(&p), 1, i ? C_MUTED : C_ACCENT);
}

/* ---------- small network icons (11 × 11) ---------- */
static void AB_CODE ab_icon(int k, int x, int y) {
	int cx = x + 5, cy = y + 5;
	switch (k) {
	case 0:                                                           /* GitHub: a cat's head */
		circle_fill(cx, cy + 1, 4, C_TEXT);
		tri_fill(cx - 4, cy - 1, cx - 4, cy - 5, cx - 1, cy - 3, C_TEXT); tri_fill(cx + 4, cy - 1, cx + 4, cy - 5, cx + 1, cy - 3, C_TEXT);
		px(cx - 2, cy + 1, C_BG); px(cx + 2, cy + 1, C_BG);
		break;
	case 1:                                                           /* Instagram: a camera */
		rrect(x, y, 11, 11, 3, C_PINK); circle_fill(cx, cy, 3, C_PINK); circle_fill(cx, cy, 1, C_BG); px(x + 8, y + 2, C_PINK);
		break;
	case 2:                                                           /* Facebook: f */
		rrect_fill(x, y, 11, 11, 2, HEXC(0x1877f2)); text(x + 4, y + 2, ABS("f"), 1, C_WHITE);
		break;
	default:                                                          /* X */
		rrect_fill(x, y, 11, 11, 2, HEXC(0x000000)); rrect(x, y, 11, 11, 2, C_LINE2);
		line(x + 3, y + 3, x + 7, y + 7, C_WHITE); line(x + 7, y + 3, x + 3, y + 7, C_WHITE);
		break;
	}
}

/* ---------- pages ---------- */
static void AB_CODE ab_page_mav(int ox, uint32_t now) {
	mood_t m = {0};
	m.blink = now - ab.blink_t0 < 140; m.happy = 1;
	pet_avatar(cfg.sp, 64 + ox, 38 + wave(now, 2400, 2), 14, m, now);
	text_center(64 + ox, 62, ABS("MAV"), 3, C_TEXT);
	ab_initial(94, ABS("Música"), ox); ab_initial(104, ABS("Amigo"), ox); ab_initial(114, ABS("Videojuegos"), ox);
	text_center(64 + ox, 132, ABS("v" MAV_VERSION), 1, C_DIM);
}
static void AB_CODE ab_page_me(int ox) {
	text_center(64 + ox, 19, ABS("Mario David"), 1, C_TEXT);
	text_center(64 + ox, 29, ABS("Alvarez Vallejo"), 1, C_TEXT);
	text_center(64 + ox, 40, ABS("@mrdavidalv"), 1, C_ACCENT);
	hline(44 + ox, 51, 40, C_LINE2);
	int y = ab_para(56, ABS("MAV empezó con un MP3 barato y una idea: hacerlo de verdad mío."), C_MUTED, ox);
	ab_para(y + 4, ABS("La idea es mía; la hice realidad con ayuda de la IA."), C_ACCENT2, ox);
}
static void AB_CODE ab_page_follow(int ox) {
	text_center(64 + ox, 18, ABS("sígueme"), 1, C_MUTED);
	text_center(64 + ox, 28, ABS("mrdavidalv"), 2, C_ACCENT);
	static const char net[4][10] AB_DATA = {"GitHub", "Instagram", "Facebook", "X"};
	for (int k = 0; k < 4; k++) {
		int y = 50 + k * 13;
		ab_icon(k, 34 + ox, y); text(51 + ox, y + 2, net[k], 1, C_TEXT);
	}
	ab_para(106, ABS("¿te gustó MAV? dale una estrella en GitHub y compártelo ♥"), C_MUTED, ox);
}
static void AB_CODE ab_page_qr(int ox) {
	text_center(64 + ox, 19, ABS("escanéame ♥"), 1, C_TEXT);
	int qx = 64 - (AB_QR_N * 3) / 2 + ox, qy = 37;
	fill(qx - 6, qy - 6, AB_QR_N * 3 + 12, AB_QR_N * 3 + 12, C_WHITE);           /* quiet zone */
	for (int r = 0; r < AB_QR_N; r++)
		for (int c = 0; c < AB_QR_N; c++)
			if (ab_qr[r] >> c & 1) fill(qx + c * 3, qy + r * 3, 3, 3, HEXC(0x000000));
	text_center(64 + ox, 136, ABS("MrDavidAlv/MAV-MP3"), 1, C_MUTED);
}

/* ---------- app ---------- */
static void AB_ENTRY ab_enter(uint32_t now) {
	ab.page = 0; ab.dir = 0; ab.t0 = now; ab.page_t0 = now - AB_SLIDE_MS; ab.next_blink = now + 1200;
}
static void AB_CODE ab_go(int d, uint32_t now) { ab.page = (ab.page + d + AB_PAGES) % AB_PAGES; ab.dir = d; ab.page_t0 = now; }
/* 1 = back to the menu */
static int AB_ENTRY ab_input(int k, uint32_t now) {
	switch (k) {
	case UI_K_UP: return 1;
	case UI_K_LEFT: ab_go(-1, now); break;
	case UI_K_RIGHT: case UI_K_OK: case UI_K_DOWN: ab_go(1, now); break;
	}
	return 0;
}
static void AB_ENTRY ab_tick(uint32_t now) {
	if ((int32_t)(now - ab.next_blink) >= 0) { ab.blink_t0 = now; ab.next_blink = now + 2200 + (now * 7) % 2500; }
	clear(C_BG);
	for (int y = 20; y < 146; y += 8) for (int x = 4; x < UI_W; x += 8) px(x, y, C_GRID);
	uint32_t dt = now - ab.page_t0;                                    /* the new page slides in (ease out) */
	int ox = 0;
	if (dt < AB_SLIDE_MS) { int r = AB_SLIDE_MS - (int)dt; ox = ab.dir * 56 * r / AB_SLIDE_MS * r / AB_SLIDE_MS; }
	switch (ab.page) {
	case 0: ab_page_mav(ox, now); break;
	case 1: ab_page_me(ox); break;
	case 2: ab_page_follow(ox); break;
	default: ab_page_qr(ox); break;
	}
	for (int i = 0; i < AB_PAGES; i++) {                               /* page dots */
		int x = 64 - (AB_PAGES * 8 - 3) / 2 + i * 8;
		if (i == ab.page) rrect_fill(x - 1, 152, 7, 4, 2, C_ACCENT); else fill(x + 1, 153, 3, 2, C_LINE2);
	}
	int nb = (int)(now / 400 % 2);
	text(4 - nb, 150, ABS("<"), 1, C_DIM); text(119 + nb, 150, ABS(">"), 1, C_DIM);
	draw_status_path(now, ABS("~/acerca de"));
}
static int AB_ENTRY ab_busy(void) { return 0; }                     /* MENU = back: holding it may reboot */

/* entry table (at the start of the loaded chunk: core/overlay.h) */
static const app_api_t OSEC(".ova_about.head") __attribute__((used)) about_api = {APP_MAGIC + APP_ID_ABOUT, ab_enter, ab_input, ab_tick, ab_busy};

#endif
