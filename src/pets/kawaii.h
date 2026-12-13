/* Cute building blocks shared by every companion: kawaii face, particles and speech bubble. */
#ifndef MAV_KAWAII_H
#define MAV_KAWAII_H
#include "../gfx/font.h"

/* phase 0..359 of a 'period' ms cycle (no overflow with a large 'now') */
static inline int phase(uint32_t now, uint32_t period) { return (int)((now % period) * 360 / period); }
static inline int wave(uint32_t now, uint32_t period, int amp) { return isin(phase(now, period)) * amp / 1024; }

typedef struct { uint8_t blink, happy, sleep, talk, eat, wow; } mood_t;

/* a big eye with sparkles (er = radius) */
static void keye(int ex, int ey, int er, mood_t m, uint16_t ink) {
	if (m.sleep) { hline(ex - er, ey + 1, 2 * er + 1, ink); px(ex - er - 1, ey, ink); px(ex + er + 1, ey, ink); return; }
	if (m.happy) {                                                   /* ^ */
		line(ex - er, ey + 1, ex, ey - er + 1, ink); line(ex, ey - er + 1, ex + er, ey + 1, ink);
		line(ex - er, ey + 2, ex, ey - er + 2, ink); line(ex, ey - er + 2, ex + er, ey + 2, ink);
		return;
	}
	if (m.blink) { hline(ex - er, ey + 1, 2 * er + 1, ink); return; }
	if (m.wow) { circle_fill(ex, ey, er + 1, ink); fill(ex - 1, ey - 1, 2, 2, C_WHITE); return; }
	ellipse_fill(ex, ey, er, er + 1, ink);
	if (er >= 2) fill(ex - er + 1, ey - er, 2, 2, C_WHITE); else px(ex - 1, ey - 1, C_WHITE);
	px(ex + er - 1, ey + er - 1, C_WHITE);
}

/* whole face: two eyes, cheeks and a little mouth. mouth: 0 = none, 1 = "w" mouth */
static void kface(int cx, int cy, int sep, int er, mood_t m, uint32_t now, uint16_t ink, int mouth) {
	keye(cx - sep, cy, er, m, ink);
	keye(cx + sep, cy, er, m, ink);
	filla(cx - sep - er - 2, cy + er + 1, 4, 2, C_PINK, 200);
	filla(cx + sep + er - 1, cy + er + 1, 4, 2, C_PINK, 200);
	if (!mouth) return;
	int my = cy + er + 2;
	if (m.eat) { if ((now / 160) % 2) fill(cx - 1, my, 3, 2, ink); else hline(cx - 1, my + 1, 3, ink); }
	else if (m.happy) { hline(cx - 2, my, 5, ink); hline(cx - 1, my + 1, 3, ink); px(cx, my + 1, C_PINK); }
	else if (m.talk && (now / 130) % 2) { fill(cx - 1, my, 3, 2, ink); px(cx, my + 1, C_PINK); }
	else if (m.sleep) px(cx, my + 1, ink);
	else if (m.wow) { hline(cx - 1, my, 3, ink); hline(cx - 1, my + 2, 3, ink); px(cx - 2, my + 1, ink); px(cx + 2, my + 1, ink); }
	else { px(cx - 2, my, ink); px(cx - 1, my + 1, ink); px(cx, my, ink); px(cx + 1, my + 1, ink); px(cx + 2, my, ink); }
}

/* ---------- particles ---------- */
enum { P_NONE, P_HEART, P_ZZZ, P_BUBBLE, P_STAR, P_NOTE };
typedef struct { int16_t x, y, vx; uint8_t kind; uint32_t t0, life; } part_t;
#define NPART 18
static part_t parts[NPART];

static void part_add(int kind, int x, int y, int vx, uint32_t now, uint32_t life) {
	int best = 0;
	for (int i = 0; i < NPART; i++) {
		if (parts[i].kind == P_NONE) { best = i; break; }
		if (parts[i].t0 < parts[best].t0) best = i;
	}
	parts[best] = (part_t){(int16_t)x, (int16_t)y, (int16_t)vx, (uint8_t)kind, now, life};
}

static const uint8_t heart5[5] = {0x0A, 0x1F, 0x1F, 0x0E, 0x04};
static void heart_px(int x, int y, uint16_t c, int t) {
	for (int r = 0; r < 5; r++) for (int k = 0; k < 5; k++) if (heart5[r] >> (4 - k) & 1) pxa(x + k, y + r, c, t);
}
static void star_px(int x, int y, uint16_t c, int t, int big) {
	pxa(x, y, c, t); pxa(x - 1, y, c, t / 2); pxa(x + 1, y, c, t / 2); pxa(x, y - 1, c, t / 2); pxa(x, y + 1, c, t / 2);
	if (big) { pxa(x - 2, y, c, t / 3); pxa(x + 2, y, c, t / 3); pxa(x, y - 2, c, t / 3); pxa(x, y + 2, c, t / 3); }
}

static void parts_draw(uint32_t now) {
	for (int i = 0; i < NPART; i++) {
		part_t *p = &parts[i];
		if (!p->kind) continue;
		uint32_t a = now - p->t0;
		if (a >= p->life) { p->kind = P_NONE; continue; }
		int k = (int)(a * 256 / p->life);                             /* 0..255 life used up */
		int t = k < 128 ? 256 : (256 - k) * 2;                        /* fade out in the second half */
		int x = p->x + p->vx * (int)a / 1000, y;
		switch (p->kind) {
		case P_HEART:
			y = p->y - (int)a * 24 / (int)p->life; x += wave(a, 700, 2);
			heart_px(x, y, i % 3 ? C_PINK : K_ACCENT, t); break;
		case P_ZZZ:
			y = p->y - (int)a * 16 / (int)p->life; x += (int)a * 7 / (int)p->life;
			text_char(x, y, 'z', k > 120 ? 2 : 1, mix(C_BG, C_MUTED, t)); break;
		case P_BUBBLE:
			y = p->y - (int)a * 40 / 1000; x += wave(a + p->t0, 900, 2);
			circle(x, y, 1 + (int)a / 700, HEXC(0xa8e6ff), t * 3 / 4); pxa(x - 1, y - 1, C_WHITE, t / 2); break;
		case P_STAR:
			y = p->y + (int)a * 6 / (int)p->life;
			star_px(x, y, HEXC(0xffd166), t, (a / 120) % 2); break;
		case P_NOTE:
			y = p->y - (int)a * 20 / (int)p->life; x += wave(a, 600, 3);
			vline(x + 2, y - 4, 5, mix(C_BG, K_ACCENT, t)); circle_fill(x + 1, y + 1, 1, mix(C_BG, K_ACCENT, t)); break;
		}
	}
}

/* ---------- speech bubble whose text types itself ---------- */
#define BUB_COLS 19
#define BUB_LINES 3

/* split the message into lines (word wrap); returns the number of lines */
static int wrap(const char *msg, int lines[BUB_LINES][BUB_COLS + 1], int len[BUB_LINES]) {
	int g[96], n = 0;
	while (*msg && n < 96) g[n++] = glyph_next(&msg);
	int nl = 0; len[0] = 0;
	for (int i = 0; i < n;) {
		int j = i; while (j < n && g[j] != 0) j++;                    /* word g[i..j) (0 = space) */
		int wl = j - i;
		if (len[nl] && len[nl] + 1 + wl > BUB_COLS) { if (nl + 1 >= BUB_LINES) break; nl++; len[nl] = 0; }
		if (len[nl]) lines[nl][len[nl]++] = 0;
		for (int k = i; k < j && len[nl] < BUB_COLS; k++) lines[nl][len[nl]++] = g[k];
		i = j + 1;
	}
	return nl + 1;
}

/* draw the bubble with the first 'shown' characters; the tail points at (tail_x, tail_y) */
static void bubble(const char *msg, int shown, int tail_x, int tail_y, int y_top) {
	int lines[BUB_LINES][BUB_COLS + 1], len[BUB_LINES];
	int nl = wrap(msg, lines, len), maxw = 0;
	for (int i = 0; i < nl; i++) if (len[i] > maxw) maxw = len[i];
	int w = maxw * 6 + 9, h = nl * 10 + 6;
	int x = tail_x - w / 2;
	if (x < 3) x = 3;
	if (x + w > UI_W - 3) x = UI_W - 3 - w;
	int y = y_top;
	rrect_fill(x, y, w, h, 5, C_PANEL2);
	rrect(x, y, w, h, 5, C_ACCENT);
	/* tail towards the companion */
	int tx = imax(x + 7, imin(x + w - 8, tail_x)), ty = imin(tail_y, y + h + 7);
	tri_fill(tx - 3, y + h - 1, tx + 3, y + h - 1, tx, ty, C_PANEL2);
	line(tx - 3, y + h - 1, tx, ty, C_ACCENT); line(tx + 3, y + h - 1, tx, ty, C_ACCENT);
	hline(tx - 2, y + h - 1, 5, C_PANEL2);
	int c = 0;
	for (int i = 0; i < nl; i++)
		for (int k = 0; k < len[i]; k++, c++) {
			if (c >= shown) return;
			glyph_draw(x + 5 + k * 6, y + 4 + i * 10, lines[i][k], 1, C_TEXT);
		}
}

#endif
